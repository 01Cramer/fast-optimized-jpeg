/*
    SPDX-FileCopyrightText: 2019-2024 Jakub Stankowski <jakub.stankowski@put.poznan.pl>
    SPDX-License-Identifier: BSD-3-Clause
*/

//===============================================================================================================================================================================================================

#include "xAppJPEGenc.h"
#include "xFmtScn.h"
#include <filesystem>

using namespace PMBB_NAMESPACE;
using namespace PMBB_NAMESPACE::JPEG;

//===============================================================================================================================================================================================================






//===============================================================================================================================================================================================================

static const std::string_view BannerString =
R"PMBBRAWSTRING(
=============================================================================
MJPEG software v2.0

Copyright (c) 2020-2024, Jakub Stankowski & Tomasz Grajek, All rights reserved.

Developed at Poznan University of Technology, Poznan, Poland
Authors: Jakub Stankowski, Tomasz Grajek

The algorithm used in this software is described in following paper:
T. Grajek, J. Stankowski, "Rate-Distortion Optimized Quantization in Motion JPEG",
30th International Conference in Central Europe on Computer Graphics, Visualization and Computer Vision : WSCG 2022,

=============================================================================

)PMBBRAWSTRING";

static const std::string_view HelpString =
R"PMBBRAWSTRING(
============================================================================= 
MJPEGenc software v2.0

Usage:

 Cmd | ParamName        | Description
 -i    InputFile          Input YUV sequence filename
 -o    OutputFile         Output MJPEG sequence filename [optional]
 -r    ReconFile          Reconstructed YUV sequence filename [optional]
 -ps   PictureSize        Size of input sequences (WxH)
 -pw   PictureWidth       Width of input sequences 
 -ph   PictureHeight      Height of input sequences
 -pt   PictureType        YCbCr / RGB   (optional, defalult YCbCr)
 -bd   BitDepth           Bit depth     (optional, default 8, up to 14) 
 -cf   ChromaFormat       Chroma format (optional, default 420) [420, 444]
 -fr   FrameRate          Sequence framerate - used to calculate bitrate (default 1) [optional]
 -sf   StartFrame         Start frame   (optional, default 0) 
 -nf   NumberOfFrames     Number of frames to be processed (optional, default -1=all)
 
 -q    Quality            JPEG Quality (Q)
 -ri   RestartInterval    Restart interval in number of MCUs [0=disabled][-1=auto calculate optimal ri] (optional, default -1) 
 -nth  NumberOfThreads    Number of threads used in parallel processing [0=disabled][-1=all] (optional, default -1) 
 -cp   CalkPSNR           Calculate PSNR for reconstructed picture (default 1) [optional]

 -oht  OptimizeHuffTable  Generate optimized Huffman tables (default 1) [optional]
 -dr   DoubleRDOQ         Use double RDOQ [0 = disable, 1 = enable basic, 2 = enable modified] (default 0) [optional]
 -rol  OptimizeLuma       Apply RDOQ to luma blocks   (default 1) [optional]
 -roc  OptimizeChroma     Apply RDOQ to chroma blocks (default 1) [optional]
 -rpz  ProcessZeroCoeffs  Try optimize coeffs initially quantized to 0 (default 0) [optional]
 -rnp  NumBlockOptPasses  Number of optimization passes over one block (default 1) [optional]
 -qtl  QuantTabLayout     Select quantization table layout used during encoding:
                          [0 = default (RFC2435), 1 = flat, 2 = semi-flat] (default 0) [optional]

 -v    VerboseLevel       Verbose level (optional, default=1)
 -c    "config.cfg"       External config file - in INI format (optional)


Example:
-i "Poznan_Street_00_1920x1088_tex_cam03.yuv" -pw 1920 -ph 1088 -o "Poznan_Street_00_1920x1088_tex_cam03_simple.mjpeg"  -r "Poznan_Street_00_1920x1088_tex_cam03_simple.yuv" -q 80 -ri 1080

==============================================================================================================
)PMBBRAWSTRING";

//===============================================================================================================================================================================================================
// Main
//===============================================================================================================================================================================================================
#ifndef APP_MAIN
#define APP_MAIN main
#endif

int32 APP_MAIN(int argc, char* argv[], char* /*envp*/[])
{
  fmt::printf("%s\n", BannerString);
  tTimePoint AppBeg = tClock::now();
  xAppJPEG AppJPEG;

  //===================================================================================================================
  //configuring
  //===================================================================================================================
  
  //parsing configuration
  AppJPEG.registerCmdParams();
  bool CfgLoadResult = AppJPEG.loadConfiguration(argc, const_cast<const char**>(argv));
  if(!CfgLoadResult) { xCfgINI::printError(AppJPEG.getErrorLog() + "\n\n", HelpString); return EXIT_FAILURE; }
  bool CfgReadResult = AppJPEG.readConfiguration();
  if(!CfgReadResult) { xCfgINI::printError(AppJPEG.getErrorLog() + "\n\n", HelpString); return EXIT_FAILURE; }
  const int32 VerboseLevel = AppJPEG.getVerboseLevel();

  if(VerboseLevel >= 2)
  { 
    fmt::print("WorkingDir = " + std::filesystem::current_path().string() + "\n\n");    
    fmt::print("Commandline args:\n"); xCfgINI::printCommandlineArgs(argc, const_cast<const char**>(argv));
  }

  //print compile time setup
  if (VerboseLevel >= 1)
  {
    fmt::print(xMiscUtilsCORE::formatCompileTimeSetup());
    fmt::print("\n");
  }

  //print config
  if(VerboseLevel >= 1) { fmt::print(AppJPEG.formatConfiguration()); fmt::print("\n"); }

  //validate file names against input parameters
  xAppJPEG::eRes ValidFilesRes = AppJPEG.validateInputFiles();
  if(ValidFilesRes == xAppJPEG::eRes::Warning) { xCfgINI::printError(std::string("PARAMETERS WARNING: Invalid parameters\n") + AppJPEG.getErrorLog()); }
  if(ValidFilesRes == xAppJPEG::eRes::Error  ) { xCfgINI::printError(std::string("PARAMETERS WARNING: Invalid parameters\n") + AppJPEG.getErrorLog()); return EXIT_FAILURE; }

  //print configuration warnings
  std::string ConfigWarnings = AppJPEG.formatWarnings();
  if(!ConfigWarnings.empty()) { fmt::print(ConfigWarnings); }

  //spacer
  fmt::print("\n\n\n");

  //===================================================================================================================
  // preparation
  //===================================================================================================================
  if(VerboseLevel >= 2) { fmt::print("Initializing:\n"); }

  xAppJPEG::eRes SeqRes = AppJPEG.setupSeqAndBuffs();
  if(SeqRes == xAppJPEG::eRes::Error) { return EXIT_FAILURE; }

  AppJPEG.createProcessors();

  //===================================================================================================================
  //running
  //===================================================================================================================
  tTimePoint PrcBeg = tClock::now();
  xAppJPEG::eRes ClcRes = AppJPEG.processAllFrames();
  if(ClcRes == xAppJPEG::eRes::Error) { return EXIT_FAILURE; }
  tTimePoint PrcEnd = tClock::now();

  //===================================================================================================================
  //finalizing
  //===================================================================================================================
  fmt::print("\n\n");
  AppJPEG.combineFrameStats  ();
  AppJPEG.ceaseSeqAndBuffs   ();

  //save results to file
  std::ofstream file("output.txt", std::ios::app);

  if (file.is_open()) {
    std::string results = AppJPEG.formatResultsFile();

    file << results;
    file.close();
  }

  //printout results
  fmt::print(AppJPEG.formatResultsStdOut());
  fmt::print("\n");
  tTimePoint AppEnd = tClock::now();
  fmt::print("TotalProcessingTime  {:.3f} s\n", std::chrono::duration_cast<tDurationS>(PrcEnd - PrcBeg).count());
  fmt::print("TotalApplicationTime {:.3f} s\n", std::chrono::duration_cast<tDurationS>(AppEnd - AppBeg).count());
  fmt::print("END-OF-LOG\n");
  fflush(stdout);

  return EXIT_SUCCESS;
}

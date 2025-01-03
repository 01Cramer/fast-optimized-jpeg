/*
    SPDX-FileCopyrightText: 2019-2024 Jakub Stankowski <jakub.stankowski@put.poznan.pl>
    SPDX-License-Identifier: BSD-3-Clause
*/

#include "xAppJPEGenc.h"
#include "xFmtScn.h"
#include "xPixelOps.h"
#include "xColorSpace.h"
#include "xDistortion.h"
#include "xMathUtils.h"
#include <numeric>

namespace PMBB_NAMESPACE::JPEG {

//===============================================================================================================================================================================================================

void xAppJPEG::registerCmdParams()
{
  //basic io
  m_CfgParser.addCmdParm("i"  , "InputFile"     , "", "InputFile"     );
  m_CfgParser.addCmdParm("o"  , "OutputFile"    , "", "OutputFile"    );
  m_CfgParser.addCmdParm("r"  , "ReconFile"     , "", "ReconFile"     );
  m_CfgParser.addCmdParm("ps" , "PictureSize"   , "", "PictureSize"   );
  m_CfgParser.addCmdParm("pw" , "PictureWidth"  , "", "PictureWidth"  );
  m_CfgParser.addCmdParm("ph" , "PictureHeight" , "", "PictureHeight" );
  m_CfgParser.addCmdParm("pt" , "PictureType"   , "", "PictureType"   );
  m_CfgParser.addCmdParm("bd" , "BitDepth"      , "", "BitDepth"      );
  m_CfgParser.addCmdParm("cf" , "ChromaFormat"  , "", "ChromaFormat"  );
  m_CfgParser.addCmdParm("fr" , "FrameRate"     , "", "FrameRate"     );
  m_CfgParser.addCmdParm("sf" , "StartFrame"    , "", "StartFrame"    );
  m_CfgParser.addCmdParm("nf" , "NumberOfFrames", "", "NumberOfFrames");
  //jpeg-specific
  m_CfgParser.addCmdParm("imp", "Implementation" , "", "Implementation" );
  m_CfgParser.addCmdParm("q"  , "Quality"        , "", "Quality"        );
  m_CfgParser.addCmdParm("ri" , "RestartInterval", "", "RestartInterval"); 
  m_CfgParser.addCmdParm("oht", "OptimizeHuffTable", "", "OptimizeHuffTable");
  m_CfgParser.addCmdParm("dr", "DoubleRDOQ", "", "DoubleRDOQ");
  //rdoq-specific
  m_CfgParser.addCmdParm("rol", "OptimizeLuma"     , "", "OptimizeLuma"     );
  m_CfgParser.addCmdParm("roc", "OptimizeChroma"   , "", "OptimizeChroma"   );
  m_CfgParser.addCmdParm("rpz", "ProcessZeroCoeffs", "", "ProcessZeroCoeffs");
  m_CfgParser.addCmdParm("rnp", "NumBlockOptPasses", "", "NumBlockOptPasses");
  m_CfgParser.addCmdParm("qtl", "QuantTabLayout"   , "", "QuantTabLayout"   );
  //validation 
  m_CfgParser.addCmdParm("ipa", "InvalidPelActn"  , "", "InvalidPelActn"  );
  m_CfgParser.addCmdParm("nma", "NameMismatchActn", "", "NameMismatchActn");
  //operation
  m_CfgParser.addCmdParm("cp" , "CalkPSNR"        , "", "CalkPSNR"        );
  m_CfgParser.addCmdParm("nth", "NumberOfThreads" , "", "NumberOfThreads" );  
  m_CfgParser.addCmdParm("v"  , "VerboseLevel"    , "", "VerboseLevel"    );  
}
bool xAppJPEG::loadConfiguration(int argc, const char* argv[])
{
  bool CommandlineResult = m_CfgParser.loadFromCmdln(argc, argv);
  if(!CommandlineResult)
  {
    m_ErrorLog += "! invalid commandline\n";
    m_ErrorLog += m_CfgParser.getParsingLog();
  }
  return CommandlineResult;
}
bool xAppJPEG::readConfiguration()
{
  bool AnyError = false;

  //basic io ----------------------------------------------------------------------------------------------------------
  m_InputFile      = m_CfgParser.getParam1stArg("InputFile"     , std::string(""));
  if(m_InputFile.empty()) { m_ErrorLog += "!  InputFile is empty\n"; AnyError = true; }
  m_OutputFile     = m_CfgParser.getParam1stArg("OutputFile"    , std::string(""));
  m_ReconFile      = m_CfgParser.getParam1stArg("ReconFile"     , std::string(""));

  if(m_CfgParser.findParam("PictureSize"))
  {
    std::string PictureSizeS = m_CfgParser.getParam1stArg("PictureSize", std::string(""));
    m_PictureSize = xFmtScn::scanResolution(PictureSizeS);
    if(m_PictureSize[0] <= 0 || m_PictureSize[1] <= 0) { m_ErrorLog += "!  Invalid PictureSize value\n"; AnyError = true; }
  }
  else
  {
    int32 PictureWidth  = m_CfgParser.getParam1stArg("PictureWidth" , NOT_VALID);
    int32 PictureHeight = m_CfgParser.getParam1stArg("PictureHeight", NOT_VALID);
    m_PictureSize.set(PictureWidth, PictureHeight);
    if(PictureWidth  <= 0) { m_ErrorLog += "!  Invalid PictureWidth value\n" ; AnyError = true; }
    if(PictureHeight <= 0) { m_ErrorLog += "!  Invalid PictureHeight value\n"; AnyError = true; }
  }

    if(m_CfgParser.findParam("PictureFormat"))
  {
    std::string PictureFormatS = m_CfgParser.getParam1stArg("PictureFormat", std::string(""));
    //TODO
    assert(0);
  }
  else
  {
    m_PictureType  = m_CfgParser.cvtParam1stArg("PictureType"   , eImgTp::YCbCr, xStr2ImgTp);
    m_BitDepth     = m_CfgParser.getParam1stArg("BitDepth"      , 8                         );  
    m_ChromaFormat = m_CfgParser.cvtParam1stArg("ChromaFormat"  , eCrF::CF420  , xStr2CrF  );
    if(m_BitDepth < 8 || m_BitDepth > 14) { m_ErrorLog += "!  Invalid or unsuported BitDepth value\n"; AnyError = true; }
    if(m_ChromaFormat == eCrF::INVALID  ) { m_ErrorLog += "!  Invalid or unsuported ChromaFormat value\n"; AnyError = true; }
  }

  m_FrameRate      = m_CfgParser.getParam1stArg("FrameRate"     , 1.0            );
  m_StartFrame     = m_CfgParser.getParam1stArg("StartFrame"    , 0              );
  if(m_StartFrame < 0) { m_ErrorLog += "!  StartFrame value cannot be negative\n"; AnyError = true; }

  m_NumberOfFrames = m_CfgParser.getParam1stArg("NumberOfFrames", -1             );  
  //jpeg-specific
  m_Implementation    = m_CfgParser.getParam1stArg("Implementation"  , 1 );
  m_Quality           = m_CfgParser.getParam1stArg("Quality"         , 99);
  m_RestartInterval   = m_CfgParser.getParam1stArg("RestartInterval" , NOT_VALID);
  m_OptimizeHuffTable = m_CfgParser.getParam1stArg("OptimizeHuffTable", 1);
  m_DoubleRDOQ        = m_CfgParser.getParam1stArg("DoubleRDOQ", 0);
  //rdoq-specific
  m_OptimizeLuma      = m_CfgParser.getParam1stArg("OptimizeLuma"     , 1);
  m_OptimizeChroma    = m_CfgParser.getParam1stArg("OptimizeChroma"   , 1);
  m_ProcessZeroCoeffs = m_CfgParser.getParam1stArg("ProcessZeroCoeffs", 0);
  m_NumBlockOptPasses = m_CfgParser.getParam1stArg("NumBlockOptPasses", 1);
  m_QuantTabLayout    = m_CfgParser.cvtParam1stArg("QuantTabLayout"   , eQTLa::Default, xStrToQTLa);
  //validation 
  m_InvalidPelActn   = m_CfgParser.cvtParam1stArg("InvalidPelActn"  , eActn::STOP, xStr2Actn);
  m_NameMismatchActn = m_CfgParser.cvtParam1stArg("NameMismatchActn", eActn::WARN, xStr2Actn);
  //operation
  m_CalkPSNR        = m_CfgParser.getParam1stArg("CalkPSNR"       , 1        );
  m_NumberOfThreads = m_CfgParser.getParam1stArg("NumberOfThreads", NOT_VALID);
  m_VerboseLevel    = m_CfgParser.getParam1stArg("VerboseLevel"   , 1        );

  //derrived
  m_Validate   = m_InvalidPelActn != eActn::SKIP;
  m_WriteBit   = !m_OutputFile.empty();
  m_WriteRecon = !m_ReconFile .empty();
  m_Decode     = m_WriteRecon || m_CalkPSNR;
  m_CvtClrSpc  = m_PictureType == eImgTp::RGB || m_PictureType == eImgTp::BGR;
  m_PicMargin  = 8;
  m_PrintFrame = m_VerboseLevel >= 2;
  m_GatherTime = m_VerboseLevel >= 3;
  m_PrintDebug = m_VerboseLevel >= 4;

  return !AnyError;
}
std::string xAppJPEG::formatConfiguration()
{
  std::string Config; Config.reserve(xMemory::c_MemSizePageBase);
  //basic io
  Config += "Run-time configuration:\n";
  Config += fmt::format("InputFile         = {}\n", m_InputFile);
  Config += fmt::format("OutputFile        = {}\n", m_OutputFile.empty() ? "(unused)" : m_OutputFile);
  Config += fmt::format("ReconFile         = {}\n", m_ReconFile .empty() ? "(unused)" : m_ReconFile );
  Config += fmt::format("PictureSize       = {}\n", xFmtScn::formatResolution(m_PictureSize));
  Config += fmt::format("PictureType       = {}\n", xImgTp2Str(m_PictureType));
  Config += fmt::format("BitDepth          = {}\n", m_BitDepth);
  Config += fmt::format("ChromaFormat      = {}\n", xCrF2Str(m_ChromaFormat));
  Config += fmt::format("FrameRate         = {}\n", m_FrameRate);
  Config += fmt::format("StartFrame        = {}\n", m_StartFrame);
  Config += fmt::format("NumberOfFrames    = {}{}\n", m_NumberOfFrames, m_NumberOfFrames == NOT_VALID ? "  (all)" : "");
  //jpeg-specific
  Config += fmt::format("Implementation    = {}\n", m_Implementation );
  Config += fmt::format("Quality           = {}\n", m_Quality        );
  Config += fmt::format("RestartInterval   = {}\n", m_RestartInterval);
  Config += fmt::format("OptimizeHuffTable = {}\n", m_OptimizeHuffTable);
  Config += fmt::format("DoubleRDOQ        = {}\n", m_DoubleRDOQ);
  //rdoq-specific
  Config += fmt::format("OptimizeLuma      = {}\n", m_OptimizeLuma     );
  Config += fmt::format("OptimizeChroma    = {}\n", m_OptimizeChroma   );
  Config += fmt::format("ProcessZeroCoeffs = {}\n", m_ProcessZeroCoeffs);
  Config += fmt::format("NumBlockOptPasses = {}\n", m_NumBlockOptPasses);
  Config += fmt::format("QuantTabLayout    = {}\n", xQTLaToStr(m_QuantTabLayout));
  //validation 
  Config += fmt::format("InvalidPelActn    = {}\n", xActn2Str(m_InvalidPelActn));
  Config += fmt::format("NameMismatchActn  = {}\n", xActn2Str(m_NameMismatchActn));
  //operation
  Config += fmt::format("CalkPSNR          = {:d}\n", m_CalkPSNR);
  Config += fmt::format("NumberOfThreads   = {}{}\n", m_NumberOfThreads, m_NumberOfThreads == NOT_VALID ? "  (all)" : "");
  Config += fmt::format("VerboseLevel      = {}\n", m_VerboseLevel);
  Config += "\n";
  //derrived
  Config += fmt::format("Run-time derrived parameters:\n");
  Config += fmt::format("WriteBitstream    = {}\n", m_WriteBit);
  Config += fmt::format("WriteRecon        = {}\n", m_WriteRecon);
  Config += fmt::format("PerformDecoding   = {}\n", m_Decode);
  Config += fmt::format("ConvertColorspace = {}\n", m_CvtClrSpc);
  Config += fmt::format("PictureMargin     = {}\n", m_PicMargin);
  Config += fmt::format("PrintFrame        = {}\n", m_PrintFrame);
  Config += fmt::format("GatherTime        = {}\n", m_GatherTime);
  Config += fmt::format("PrintDebug        = {}\n", m_PrintDebug);

  return Config;
}
xAppJPEG::eRes xAppJPEG::validateInputFiles()
{
  bool AnyError = false;

  if(m_NameMismatchActn == eActn::WARN || m_NameMismatchActn == eActn::STOP)
  {
    const auto [ValidI, MessageI] = xFileNameScn::validateFileParams(m_InputFile, m_PictureSize, m_BitDepth, m_ChromaFormat);
    if(!ValidI) { m_ErrorLog += MessageI; AnyError = true; }
  }

  if(AnyError) { return m_NameMismatchActn == eActn::STOP ? eRes::Error : eRes::Warning; }
  return eRes::Good;
}
std::string xAppJPEG::formatWarnings()
{
  std::string Warnings = "";
  return Warnings;
}

//---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------

xAppJPEG::eRes xAppJPEG::setupSeqAndBuffs()
{
  //check if file exists
  if(!xFile::exists(m_InputFile)) { xCfgINI::printError(fmt::format("ERROR --> InputFile does not exist ({})", m_InputFile)); return eRes::Error; }

  //file size
  int64 SizeOfInputFile = xFile::size(m_InputFile);
  if(m_VerboseLevel >= 1) { fmt::print("SizeOfInputFile = {}\n", SizeOfInputFile); }
  
  //num of frames per input file
  eCrF  TmpFormat   = m_PictureType == eImgTp::RGB ? eCrF::CF444 : m_ChromaFormat;
  int32 NumOfFrames = xSeq::calcNumFramesInFile(m_PictureSize, m_BitDepth, TmpFormat, SizeOfInputFile);
  if(m_VerboseLevel >= 1) { fmt::print("DetectedFrames  = {}\n", NumOfFrames); }
  if(m_StartFrame >= NumOfFrames) { xCfgINI::printError(fmt::format("ERROR --> StartFrame >= DetectedFrames for ({})", m_InputFile)); return eRes::Error; }

  //num of frames to process
  int32 MinSeqNumFrames = NumOfFrames;
  int32 MinSeqRemFrames = NumOfFrames - m_StartFrame;
  m_NumFrames           = xMin(m_NumberOfFrames > 0 ? m_NumberOfFrames : MinSeqNumFrames, MinSeqRemFrames);
  int32 FirstFrame = xMin(m_StartFrame, NumOfFrames - 1);
  if(m_VerboseLevel >= 1) { fmt::print("FramesToProcess = {}\n", m_NumFrames); }
  fmt::print("\n");
  
  //buffers
  m_PicOrg4XX = new xPicYUV(m_PictureSize, m_BitDepth, m_ChromaFormat, m_PicMargin);
  if(m_Decode) { m_PicRec4XX = new xPicYUV(m_PictureSize, m_BitDepth, m_ChromaFormat, m_PicMargin); }
  if(m_PictureType == eImgTp::RGB)
  {
    m_PicOrgRGB = new xPicP(m_PictureSize, m_BitDepth, 0);
    if(m_Decode) { m_PicRecRGB = new xPicP(m_PictureSize, m_BitDepth, 0); }
    if(m_ChromaFormat != eCrF::CF444)
    {
      m_PicOrg444 = new xPicYUV(m_PictureSize, m_BitDepth, eCrF::CF444, m_PicMargin);
      if(m_Decode) { m_PicRec444 = new xPicYUV(m_PictureSize, m_BitDepth, eCrF::CF444, m_PicMargin); }
    }
  }

  //sequences
  if(m_PictureType == eImgTp::YCbCr)
  {
    {
      m_SeqOrgYUV = new xSeqYUV(m_PictureSize, m_BitDepth, m_ChromaFormat);
      bool OpenSucces = (bool)(m_SeqOrgYUV->openFile(m_InputFile, xSeq::eMode::Read));
      if(!OpenSucces) { xCfgINI::printError(fmt::format("ERROR --> InputFile opening failure ({})", m_InputFile)); return eRes::Error; }
      if(FirstFrame != 0) { m_SeqOrgYUV->seekFrame(FirstFrame); }
    }

    if(m_WriteRecon)
    {
      m_SeqRecYUV = new xSeqYUV(m_PictureSize, m_BitDepth, m_ChromaFormat);
      bool OpenSucces = (bool)(m_SeqRecYUV->openFile(m_ReconFile, xSeq::eMode::Write));
      if(!OpenSucces) { xCfgINI::printError(fmt::format("ERROR --> ReconFile opening failure ({})", m_ReconFile)); return eRes::Error; }
    }
  }
  if(m_PictureType == eImgTp::RGB)
  {
    {
      m_SeqOrgRGB = new xSeq(m_PictureSize, m_BitDepth, eCrF::CF444);
      bool OpenSucces = (bool)(m_SeqOrgRGB->openFile(m_InputFile, xSeq::eMode::Read));
      if(!OpenSucces) { xCfgINI::printError(fmt::format("ERROR --> InputFile opening failure ({})", m_InputFile)); return eRes::Error; }
      if(FirstFrame != 0) { m_SeqOrgYUV->seekFrame(FirstFrame); }
    }

    if(m_WriteRecon)
    {
      m_SeqRecRGB = new xSeq(m_PictureSize, m_BitDepth, eCrF::CF444);
      bool OpenSucces = (bool)(m_SeqRecRGB->openFile(m_ReconFile, xSeq::eMode::Write));
      if(!OpenSucces) { xCfgINI::printError(fmt::format("ERROR --> ReconFile opening failure ({})", m_ReconFile)); return eRes::Error; }
    }
  }

  //byte buffer & file
  m_OutBuffer.create(m_PictureSize.getMul() * 4);
  if(m_WriteBit)
  { 
    bool OpenSucces = m_OutFile.openFile(m_OutputFile, xStream::eMode::Write);
    if(!OpenSucces) { xCfgINI::printError(fmt::format("ERROR --> OutputFile opening failure ({})", m_OutputFile)); return eRes::Error; }
  }

  return eRes::Good;
}
xAppJPEG::eRes xAppJPEG::ceaseSeqAndBuffs()
{
  if(m_WriteBit) { m_OutFile.flush(); m_OutFile.closeFile(); }
  //TODO

  return eRes::Good;
}
void xAppJPEG::createProcessors()
{
  switch(m_Implementation)
  {
  case 0:
    m_EncoderSimple.setVerboseLevel(m_VerboseLevel);
    m_EncoderSimple.create();
    m_EncoderSimple.init(m_PictureSize, m_ChromaFormat, m_Quality, m_RestartInterval, true, true, true);
    m_EncoderSimple.setGatherTimeStats(m_PrintDebug);
    if(m_Decode)
    {
      m_DecoderSimple.setVerboseLevel(m_VerboseLevel);
      m_DecoderSimple.create();
      m_DecoderSimple.setGatherTimeStats(m_PrintDebug);
    }
    break;
  case 1:
    m_EncoderRDOQ.setVerboseLevel(m_VerboseLevel);
    m_EncoderRDOQ.create(m_PictureSize, m_ChromaFormat);
    m_EncoderRDOQ.initBaseMarkers();
    m_EncoderRDOQ.initQuant(m_Quality, m_QuantTabLayout);
    m_EncoderRDOQ.setThreadPool(m_NumberOfThreads, m_PictureSize[0] * m_PictureSize[1]);
    m_EncoderRDOQ.initEntropy(m_RestartInterval);
    m_EncoderRDOQ.setMarkerEmit(true, true, true);
    m_EncoderRDOQ.setHuffmanOptimization(m_OptimizeHuffTable);
    m_EncoderRDOQ.setRDOQ(m_OptimizeLuma, m_OptimizeChroma, m_ProcessZeroCoeffs, m_NumBlockOptPasses, m_DoubleRDOQ);
    m_EncoderRDOQ.setGatherTimeStats(m_PrintDebug);
    if(m_Decode)
    {
      m_DecoderSimple.setVerboseLevel(m_VerboseLevel);
      m_DecoderSimple.create();
      m_DecoderSimple.setGatherTimeStats(m_PrintDebug);
      m_DecoderSimple.passThreadPool(m_EncoderRDOQ.getThreadPool());
      if(m_RestartInterval != 0 && m_NumberOfThreads != 0){ m_DecoderSimple.initParallel(m_PictureSize, m_ChromaFormat, m_RestartInterval); }
    }
    break;
#if X_PMBB_HAS_JPEG_TURBO
  case 2:
    m_EncoderTurbo.create(m_PictureSize, m_ChromaFormat);
    m_EncoderTurbo.init(m_Quality, true, true, false, 0);
    m_EncoderTurbo.setGatherTimeStats(m_PrintDebug);
    m_DecoderTurbo.create(m_PictureSize, m_ChromaFormat);
    if(m_Decode)
    {
      m_DecoderTurbo.init(true);
      m_DecoderTurbo.setGatherTimeStats(m_PrintDebug);
    }
    break;
#endif //X_PMBB_HAS_JPEG_TURBO
  default: assert(0); break;
  }

  m_FramePSNR_YUV.resize(m_NumFrames, xMakeVec4<flt64>(std::numeric_limits<flt64>::quiet_NaN()));
  if(m_CvtClrSpc) { m_FramePSNR_RGB.resize(m_NumFrames, xMakeVec4<flt64>(std::numeric_limits<flt64>::quiet_NaN())); }
  m_FrameBits    .resize(m_NumFrames, 0);
}

//---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------

xAppJPEG::eRes xAppJPEG::processAllFrames()
{
  for(int32 f = 0; f < m_NumFrames; f++)
  {
    if(m_PrintDebug) { fmt::print("Frame {:08d}  ", f); }

    tTimePoint T0 = m_GatherTime ? tClock::now() : tTimePoint::min();

    //reading
    bool ReadOK = !m_CvtClrSpc ? (bool)(m_SeqOrgYUV->readFrame(m_PicOrg4XX)) : (bool)(m_SeqOrgRGB->readFrame(m_PicOrgRGB));
    if(!ReadOK) { xCfgINI::printError(fmt::format("ERROR --> InputFile read error ({})", m_InputFile)); return eRes::Error; }
    tTimePoint T1 = m_GatherTime ? tClock::now() : tTimePoint::min();

    //validation
    if(m_Validate)
    {
      eRes ValidationRes = validateFrames(f);
      if(ValidationRes != eRes::Good) { return eRes::Error; }
    }

    tTimePoint T2 = m_GatherTime ? tClock::now() : tTimePoint::min();

    if(m_CvtClrSpc) { cvtRGBtoYCbCr(f); }

    tTimePoint T3 = m_GatherTime ? tClock::now() : tTimePoint::min();

    //encoding
    m_OutBuffer.reset();
    switch(m_Implementation)
    {
      case 0: m_EncoderSimple.encode(m_PicOrg4XX, &m_OutBuffer); break;
      case 1: m_EncoderRDOQ  .encode(m_PicOrg4XX, &m_OutBuffer); break;
#if X_PMBB_HAS_JPEG_TURBO
      case 2: m_EncoderTurbo .encode(m_PicOrg4XX, &m_OutBuffer); break;
#endif //X_PMBB_HAS_JPEG_TURBO
    }    

    tTimePoint T4 = m_GatherTime ? tClock::now() : tTimePoint::min();

    //writting output
    m_FrameBits[f] = m_OutBuffer.getDataSize() << 3;
    if(m_WriteBit) { m_OutBuffer.write(&m_OutFile); }
    m_OutFile.flush();

    tTimePoint T5 = m_GatherTime ? tClock::now() : tTimePoint::min();

    //jpeg decompression   
    if(m_Decode)
    {
      if(m_Implementation < 2) { m_DecoderSimple.init(&m_OutBuffer); }
      switch(m_Implementation)
      {
      case 0: m_DecoderSimple.decode(&m_OutBuffer, m_PicRec4XX); break;
      case 1: m_DecoderSimple.decode(&m_OutBuffer, m_PicRec4XX); break;
#if X_PMBB_HAS_JPEG_TURBO
      case 2: m_DecoderTurbo .decode(&m_OutBuffer, m_PicRec4XX); break;
#endif //X_PMBB_HAS_JPEG_TURBO
      }      
    }

    tTimePoint T6 = m_GatherTime ? tClock::now() : tTimePoint::min();

    if(m_CvtClrSpc) { cvtYCbCrToRGB(f); }

    tTimePoint T7 = m_GatherTime ? tClock::now() : tTimePoint::min();

    //write recon
    if(m_WriteRecon)
    {
      bool WriteOK = !m_CvtClrSpc ? (bool)(m_SeqRecYUV->writeFrame(m_PicRec4XX)) : (bool)(m_SeqRecRGB->writeFrame(m_PicRecRGB));
      if(!WriteOK) { xCfgINI::printError(fmt::format("ERROR --> InputFile write error ({})", m_ReconFile)); return eRes::Error; }
    }

    tTimePoint T8 = m_GatherTime ? tClock::now() : tTimePoint::min();

    if(m_CalkPSNR)
    {
      m_FramePSNR_YUV[f] = calcPicPSNR(m_PicRec4XX, m_PicOrg4XX);
      if(m_CvtClrSpc) { m_FramePSNR_RGB[f] = calcPicPSNR(m_PicRecRGB, m_PicOrgRGB); }
    }

    tTimePoint T9 = m_GatherTime ? tClock::now() : tTimePoint::min();

    if(m_GatherTime)
    {
      m_Duration_LoadOrg += T1 - T0;
      m_DurationValidate += T2 - T1;
      m_Duration_RGB2YUV += T3 - T2;
      m_Duration__Encode += T4 - T3;
      m_DurationWriteBit += T5 - T4;
      m_Duration__Decode += T6 - T5;
      m_Duration_YUV2RGB += T7 - T6;
      m_DurationWriteRec += T8 - T7;
      m_DurationCalcPSNR += T9 - T8;
    }

    if(m_PrintDebug) { fmt::print("\n"); }
  }
  if (m_Implementation == 1)
  {
      if (m_NumberOfThreads != 0) {
          m_EncoderRDOQ.getThreadPool()->destroy();
          if (m_RestartInterval != 0)
          {
              delete[] m_EncoderRDOQ.getParallelEntropyEnc();
              delete[] m_EncoderRDOQ.getTmpSliceBuffer();
              delete[] m_EncoderRDOQ.getSliceBuffer();
              delete[] m_EncoderRDOQ.getEstNumBitsSlice();
              delete[] m_DecoderSimple.getParallelEntropyBuffer();
              delete[] m_DecoderSimple.getParallelEntropyDecoder();
              if (m_EncoderRDOQ.getUseRDOQ())
              {
                  m_EncoderRDOQ.getEntropyEstimator()->destroyParallelDC();
              }
          }
      }
  }
  return eRes::Good;
}

xAppJPEG::eRes xAppJPEG::validateFrames(int32 /**/)
{
  bool CheckOK = true;
  if(!m_CvtClrSpc)
  {
    CheckOK = m_PicOrg4XX->check(m_InputFile);
    if(m_InvalidPelActn == eActn::CNCL && !CheckOK) { m_PicOrg4XX->conceal(); }
  }
  else
  {
    CheckOK = m_PicOrgRGB->check(m_InputFile);
    if(m_InvalidPelActn == eActn::CNCL && !CheckOK) { m_PicOrgRGB->conceal(); }
  }

  if(m_InvalidPelActn==eActn::STOP && !CheckOK) { xCfgINI::printError(fmt::format("ERROR --> InputFile contains invalid values ({})", m_InputFile)); return eRes::Error; }

  return eRes::Good;
}
void xAppJPEG::cvtRGBtoYCbCr(int32 /**/)
{
  if(m_ChromaFormat == eCrF::CF444)
  {
    xColorSpace::ConvertRGB2YCbCr(m_PicOrg4XX->getAddr(eCmp::LM), m_PicOrg4XX->getAddr(eCmp::CB), m_PicOrg4XX->getAddr(eCmp::CR),
      m_PicOrgRGB->getAddr(eCmp::R), m_PicOrgRGB->getAddr(eCmp::G), m_PicOrgRGB->getAddr(eCmp::B),
      m_PicOrg4XX->getStride(eCmp::LM), m_PicOrgRGB->getStride(), m_PicOrg4XX->getWidth(eCmp::LM), m_PicOrg4XX->getHeight(eCmp::LM),
      m_PicOrg4XX->getBitDepth(), eClrSpcLC::BT601);      
  }
  else
  {
    xColorSpace::ConvertRGB2YCbCr(m_PicOrg444->getAddr(eCmp::LM), m_PicOrg444->getAddr(eCmp::CB), m_PicOrg444->getAddr(eCmp::CR),
      m_PicOrgRGB->getAddr(eCmp::R), m_PicOrgRGB->getAddr(eCmp::G), m_PicOrgRGB->getAddr(eCmp::B),
      m_PicOrg444->getStride(eCmp::LM), m_PicOrgRGB->getStride(), m_PicOrg444->getWidth(eCmp::LM), m_PicOrg444->getHeight(eCmp::LM),
      m_PicOrg444->getBitDepth(), eClrSpcLC::BT601);

     xPixelOps::Copy(m_PicOrg4XX->getAddr(eCmp::LM), m_PicOrg444->getAddr(eCmp::LM), m_PicOrg4XX->getStride(eCmp::LM), m_PicOrg444->getStride(eCmp::LM), m_PicOrg4XX->getWidth(eCmp::LM), m_PicOrg4XX->getHeight(eCmp::LM));

    if(m_ChromaFormat == eCrF::CF422)
    {
      xPixelOps::DownsampleH(m_PicOrg4XX->getAddr(eCmp::CB), m_PicOrg444->getAddr(eCmp::CB), m_PicOrg4XX->getStride(eCmp::CB), m_PicOrg444->getStride(eCmp::CB), m_PicOrg4XX->getWidth(eCmp::CB), m_PicOrg4XX->getHeight(eCmp::CB));
      xPixelOps::DownsampleH(m_PicOrg4XX->getAddr(eCmp::CR), m_PicOrg444->getAddr(eCmp::CR), m_PicOrg4XX->getStride(eCmp::CR), m_PicOrg444->getStride(eCmp::CR), m_PicOrg4XX->getWidth(eCmp::CR), m_PicOrg4XX->getHeight(eCmp::CR));
    }
    else //420
    {
      xPixelOps::DownsampleHV(m_PicOrg4XX->getAddr(eCmp::CB), m_PicOrg444->getAddr(eCmp::CB), m_PicOrg4XX->getStride(eCmp::CB), m_PicOrg444->getStride(eCmp::CB), m_PicOrg4XX->getWidth(eCmp::CB), m_PicOrg4XX->getHeight(eCmp::CB));
      xPixelOps::DownsampleHV(m_PicOrg4XX->getAddr(eCmp::CR), m_PicOrg444->getAddr(eCmp::CR), m_PicOrg4XX->getStride(eCmp::CR), m_PicOrg444->getStride(eCmp::CR), m_PicOrg4XX->getWidth(eCmp::CR), m_PicOrg4XX->getHeight(eCmp::CR));
    }
  }
}
void xAppJPEG::cvtYCbCrToRGB(int32 /**/)
{
  if(m_ChromaFormat == eCrF::CF444)
  {
    xColorSpace::ConvertYCbCr2RGB(m_PicRecRGB->getAddr(eCmp::R), m_PicRecRGB->getAddr(eCmp::G), m_PicRecRGB->getAddr(eCmp::B), 
      m_PicRec4XX->getAddr(eCmp::LM), m_PicRec4XX->getAddr(eCmp::CB), m_PicRec4XX->getAddr(eCmp::CR),
      m_PicRecRGB->getStride(), m_PicRec4XX->getStride(eCmp::LM), m_PicRecRGB->getWidth(), m_PicRecRGB->getHeight(),
      m_PicRecRGB->getBitDepth(), eClrSpcLC::BT601);
  }
  else
  {
    if(m_ChromaFormat == eCrF::CF422)
    {
      xPixelOps::UpsampleH(m_PicRec444->getAddr(eCmp::CB), m_PicRec4XX->getAddr(eCmp::CB), m_PicRec444->getStride(eCmp::CB), m_PicRec4XX->getStride(eCmp::CB), m_PicRec444->getWidth(eCmp::CB), m_PicRec444->getHeight(eCmp::CB));
      xPixelOps::UpsampleH(m_PicRec444->getAddr(eCmp::CR), m_PicRec4XX->getAddr(eCmp::CR), m_PicRec444->getStride(eCmp::CR), m_PicRec4XX->getStride(eCmp::CR), m_PicRec444->getWidth(eCmp::CR), m_PicRec444->getHeight(eCmp::CR));
    }
    else //420
    {
      xPixelOps::UpsampleHV(m_PicRec444->getAddr(eCmp::CB), m_PicRec4XX->getAddr(eCmp::CB), m_PicRec444->getStride(eCmp::CB), m_PicRec4XX->getStride(eCmp::CB), m_PicRec444->getWidth(eCmp::CB), m_PicRec444->getHeight(eCmp::CB));
      xPixelOps::UpsampleHV(m_PicRec444->getAddr(eCmp::CR), m_PicRec4XX->getAddr(eCmp::CR), m_PicRec444->getStride(eCmp::CR), m_PicRec4XX->getStride(eCmp::CR), m_PicRec444->getWidth(eCmp::CR), m_PicRec444->getHeight(eCmp::CR));
    }

    xPixelOps::Copy(m_PicRec444->getAddr(eCmp::LM), m_PicRec4XX->getAddr(eCmp::LM), m_PicRec444->getStride(eCmp::LM), m_PicRec4XX->getStride(eCmp::LM), m_PicRec4XX->getWidth(eCmp::LM), m_PicRec4XX->getHeight(eCmp::LM));

    xColorSpace::ConvertYCbCr2RGB(m_PicRecRGB->getAddr(eCmp::R), m_PicRecRGB->getAddr(eCmp::G), m_PicRecRGB->getAddr(eCmp::B),
      m_PicRec444->getAddr(eCmp::LM), m_PicRec444->getAddr(eCmp::CB), m_PicRec444->getAddr(eCmp::CR),
      m_PicRecRGB->getStride(), m_PicRec444->getStride(eCmp::LM), m_PicRecRGB->getWidth(), m_PicRecRGB->getHeight(),
      m_PicRecRGB->getBitDepth(), eClrSpcLC::BT601);
  }
}
flt64V4 xAppJPEG::calcPicPSNR(const xPicP* Tst, const xPicP* Ref)
{
  assert(Ref != nullptr && Tst != nullptr);
  assert(Ref->isCompatible(Tst));

  flt64V4 PSNR = xMakeVec4(flt64_max);
  for(int32 CmpIdx = 0; CmpIdx < Tst->getNumCmps(); CmpIdx++)
  {
    PSNR[CmpIdx] = calcCmpPSNR(Tst, Ref, (eCmp)CmpIdx);
  }
  return PSNR;
}
flt64 xAppJPEG::calcCmpPSNR(const xPicP* Tst, const xPicP* Ref, eCmp CmpId)
{
  const int32   Width     = Ref->getWidth ();
  const int32   Height    = Ref->getHeight();
  const uint16* TstPtr    = Tst->getAddr  (CmpId);
  const uint16* RefPtr    = Ref->getAddr  (CmpId);
  const int32   TstStride = Tst->getStride();
  const int32   RefStride = Ref->getStride();

  uint64 SSD = xDistortion::CalcSSD(TstPtr, RefPtr, TstStride, RefStride, Width, Height);

  uint64 NumPoints = Width * Height;
  uint64 MaxValue  = xBitDepth2MaxValue(Tst->getBitDepth());
  uint64 MAX       = (NumPoints) * xPow2(MaxValue);
  flt64  PSNR      = SSD > 0 ? 10.0 * log10((flt64)MAX / SSD) : flt64_max;

  return PSNR;
}
flt64V4 xAppJPEG::calcPicPSNR(const xPicYUV* Tst, const xPicYUV* Ref)
{
  assert(Ref != nullptr && Tst != nullptr);
  assert(Ref->isCompatible(Tst));

  flt64V4 PSNR = xMakeVec4(flt64_max);
  for(int32 CmpIdx = 0; CmpIdx < Tst->getNumCmps(); CmpIdx++)
  {
    PSNR[CmpIdx] = calcCmpPSNR(Tst, Ref, (eCmp)CmpIdx);
  }
  return PSNR;
}
flt64 xAppJPEG::calcCmpPSNR(const xPicYUV* Tst, const xPicYUV* Ref, eCmp CmpId)
{
  const int32   Width     = Ref->getWidth (CmpId);
  const int32   Height    = Ref->getHeight(CmpId);
  const uint16* TstPtr    = Tst->getAddr  (CmpId);
  const uint16* RefPtr    = Ref->getAddr  (CmpId);
  const int32   TstStride = Tst->getStride(CmpId);
  const int32   RefStride = Ref->getStride(CmpId);

  uint64 SSD = xDistortion::CalcSSD(TstPtr, RefPtr, TstStride, RefStride, Width, Height);

  uint64 NumPoints = Width * Height;
  uint64 MaxValue  = xBitDepth2MaxValue(Tst->getBitDepth());
  uint64 MAX       = (NumPoints) * xPow2(MaxValue);
  flt64  PSNR      = SSD > 0 ? 10.0 * log10((flt64)MAX / SSD) : flt64_max;

  return PSNR;
}

void xAppJPEG::combineFrameStats()
{
  m_AvgPSNR_YUV       = xKBNS::Accumulate(m_FramePSNR_YUV) / m_NumFrames;
  if(m_CvtClrSpc) { m_AvgPSNR_RGB = xKBNS::Accumulate(m_FramePSNR_RGB) / m_NumFrames; }
  uint64 TotalBits    = std::accumulate(m_FrameBits.begin(), m_FrameBits.end(), (uint64)0);
  int32  OneFrameSize = !m_CvtClrSpc ? m_SeqOrgYUV->getOneFrameSize() : m_SeqOrgRGB->getOneFrameSize();
  m_AvgFrameBytes     = (flt64)(TotalBits) / (flt64)(m_NumFrames * 8);
  m_Bitrate           = (flt64)(TotalBits*m_FrameRate)/((flt64)(m_NumFrames));
  m_BitsPerPixel      = (flt64)(TotalBits)/(flt64)((uint64)m_NumFrames*m_PictureSize.getMul());
  m_ComprRatio        = m_AvgFrameBytes / (flt64)(OneFrameSize);
}

std::string xAppJPEG::formatResultsStdOut()
{
  std::string Result; Result.reserve(xMemory::c_MemSizePageBase);

  Result += "SUMMARY:\n";
  Result += fmt::format("TotalFrames         = {}\n"         , m_NumFrames      );
  Result += fmt::format("Bitrate             = {:.3f} kiB/s\n", m_Bitrate/1024  );
  Result += fmt::format("PSNR-Y              = {:.6f} dB\n"   , m_AvgPSNR_YUV[0]);
  Result += fmt::format("PSNR-Cb             = {:.6f} dB\n"   , m_AvgPSNR_YUV[1]);
  Result += fmt::format("PSNR-Cr             = {:.6f} dB\n"   , m_AvgPSNR_YUV[2]);
  if(m_CvtClrSpc)
  {
    Result += fmt::format("PSNR-R              = {:10.6f} dB\n", m_AvgPSNR_RGB[0]);
    Result += fmt::format("PSNR-G              = {:10.6f} dB\n", m_AvgPSNR_RGB[1]);
    Result += fmt::format("PSNR-B              = {:10.6f} dB\n", m_AvgPSNR_RGB[2]);
  }
  Result += fmt::format("AverageFrameSize    = {:.4f} Bytes\n"     , m_AvgFrameBytes);
  Result += fmt::format("AverageBitsPerPixel = {:.4f} Bits/Pixel\n", m_BitsPerPixel );
  Result += fmt::format("CompressionRatio    = {:.4f}\n"           , m_ComprRatio   );

  if(m_GatherTime)
  {
    tDurationUS AvgDuration_LoadOrg = std::chrono::duration_cast<tDurationUS>(m_Duration_LoadOrg) / m_NumFrames;
    tDurationUS AvgDurationValidate = std::chrono::duration_cast<tDurationUS>(m_DurationValidate) / m_NumFrames;
    tDurationUS AvgDuration_RGB2YUV = std::chrono::duration_cast<tDurationUS>(m_Duration_RGB2YUV) / m_NumFrames;
    tDurationUS AvgDuration__Encode = std::chrono::duration_cast<tDurationUS>(m_Duration__Encode) / m_NumFrames;
    tDurationUS AvgDurationWriteBit = std::chrono::duration_cast<tDurationUS>(m_DurationWriteBit) / m_NumFrames;
    tDurationUS AvgDuration__Decode = std::chrono::duration_cast<tDurationUS>(m_Duration__Decode) / m_NumFrames;
    tDurationUS AvgDuration_YUV2RGB = std::chrono::duration_cast<tDurationUS>(m_Duration_YUV2RGB) / m_NumFrames;
    tDurationUS AvgDurationWriteRec = std::chrono::duration_cast<tDurationUS>(m_DurationWriteRec) / m_NumFrames;
    tDurationUS AvgDurationCalcPSNR = std::chrono::duration_cast<tDurationUS>(m_DurationCalcPSNR) / m_NumFrames;

    Result += "\nTIME:\n";
                       Result += fmt::format("AvgTime       LoadOrg {:9.2f} us\n", AvgDuration_LoadOrg.count());
    if(m_Validate  ) { Result += fmt::format("AvgTime      Validate {:9.2f} us\n", AvgDurationValidate.count()); }
    if(m_CvtClrSpc ) { Result += fmt::format("AvgTime       RGB2YUV {:9.2f} us\n", AvgDuration_RGB2YUV.count()); }
                       Result += fmt::format("AvgTime        Encode {:9.2f} us\n", AvgDuration__Encode.count());
    if(m_WriteBit  ) { Result += fmt::format("AvgTime      WriteBit {:9.2f} us\n", AvgDurationWriteBit.count()); }
    if(m_Decode    ) { Result += fmt::format("AvgTime        Decode {:9.2f} us\n", AvgDuration__Decode.count()); }
    if(m_CvtClrSpc ) { Result += fmt::format("AvgTime       YUV2RGB {:9.2f} us\n", AvgDuration_YUV2RGB.count()); }
    if(m_WriteRecon) { Result += fmt::format("AvgTime      WriteRec {:9.2f} us\n", AvgDurationWriteRec.count()); }
    if(m_CalkPSNR  ) { Result += fmt::format("AvgTime      CalcPSNR {:9.2f} us\n", AvgDurationCalcPSNR.count()); }
  }

  if(m_PrintDebug)
  {
    Result += fmt::format("\nENCODER TIME STATS:\n");
    switch(m_Implementation)
    {
    case 0: Result += m_EncoderSimple.formatAndResetStats("  ") + "\n"; break;
    case 1: Result += m_EncoderRDOQ  .formatAndResetStats("  ") + "\n"; break;
#if X_PMBB_HAS_JPEG_TURBO
    case 2: Result += m_EncoderTurbo .formatAndResetStats("  ") + "\n"; break;
#endif //X_PMBB_HAS_JPEG_TURBO
    }
    if(m_Decode)
    {
      Result += fmt::format("DECODER TIME STATS:\n");
      switch(m_Implementation)
      {
      case 0: Result += m_DecoderSimple.formatAndResetStats("  ") + "\n"; break;
      case 1: Result += m_DecoderSimple.formatAndResetStats("  ") + "\n"; break;
#if X_PMBB_HAS_JPEG_TURBO
      case 2: Result += m_DecoderTurbo .formatAndResetStats("  ") + "\n"; break;
#endif //X_PMBB_HAS_JPEG_TURBO
      }
    }
  }
  return Result;
}
std::string xAppJPEG::formatResultsFile()
{
  std::string Result; Result.reserve(xMemory::c_MemSizePageBase);

  Result += fmt::format("Quality = {}\n", m_Quality);
  Result += fmt::format("Bitrate = {:.3f} kiB/s\n", m_Bitrate / 1024);
  Result += fmt::format("PSNR-Y = {:.6f} dB\n", m_AvgPSNR_YUV[0]);

  return Result;
}
//===============================================================================================================================================================================================================

} //end of namespace PMBB::JPEG
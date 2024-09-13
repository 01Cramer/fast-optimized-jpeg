/*
    SPDX-FileCopyrightText: 2019-2024 Jakub Stankowski <jakub.stankowski@put.poznan.pl>
    SPDX-License-Identifier: BSD-3-Clause
*/

//===============================================================================================================================================================================================================

#include "xCommonDefJPEG.h"
#include "xCfgINI.h"
#include "xFile.h"
#include "xSeqYUV.h"
#include "xPicYUV.h"
#include "xJPEG_CodecSimple.h"
#include "xJPEG_Encoder.h"
#include "xMiscUtilsCORE.h"

namespace PMBB_NAMESPACE::JPEG {

//===============================================================================================================================================================================================================

class xAppJPEG
{
public:
  enum class eRes : int32
  {
    Unknown = -1,
    Good        ,
    Warning     ,
    Error        
  };

protected:
  xCfgINI::xParser m_CfgParser;
  std::string      m_ErrorLog;

public:
  //basic io
  std::string m_InputFile     ;  
  std::string m_OutputFile    ;  
  std::string m_ReconFile     ;  
  int32V2     m_PictureSize   ;
  eImgTp      m_PictureType   ;  
  int32       m_BitDepth      ;  
  eCrF        m_ChromaFormat  ;  
  flt64       m_FrameRate     ;  
  int32       m_StartFrame    ;  
  int32       m_NumberOfFrames;
  //jpeg-specific
  int32       m_Implementation ;
  int32       m_Quality        ;
  int32       m_RestartInterval;
  int32       m_OptimizeHuffTable;
  int32       m_DoubleRDOQ;
  //rdoq-specific
  int32       m_OptimizeLuma     ;
  int32       m_OptimizeChroma   ;
  int32       m_ProcessZeroCoeffs;
  int32       m_NumBlockOptPasses;
  eQTLa       m_QuantTabLayout   ;
  //validation 
  eActn       m_InvalidPelActn  ;
  eActn       m_NameMismatchActn;
  //operation
  int32       m_CalkPSNR       ;
  int32       m_NumberOfThreads;
  int32       m_VerboseLevel   ;

  //derrived
  bool  m_Validate;
  bool  m_WriteBit;
  bool  m_WriteRecon;
  bool  m_Decode;
  bool  m_CvtClrSpc;
  int32 m_PicMargin;
  bool  m_PrintFrame;
  bool  m_GatherTime;
  bool  m_PrintDebug;


protected:
  //processing data
  int32 m_NumFrames = 0;

  //sequences and buffers
  xSeq*    m_SeqOrgRGB = nullptr; 
  xPicP*   m_PicOrgRGB = nullptr;
  xPicYUV* m_PicOrg444 = nullptr;
  xPicYUV* m_PicOrg4XX = nullptr;
  xPicYUV* m_PicRec4XX = nullptr;
  xPicYUV* m_PicRec444 = nullptr;
  xPicP*   m_PicRecRGB = nullptr; 
  xSeq*    m_SeqRecRGB = nullptr; 

  xSeqYUV* m_SeqOrgYUV = nullptr;
  xSeqYUV* m_SeqRecYUV = nullptr;

  xByteBuffer  m_OutBuffer;
  xStream      m_OutFile;

  //encoders and decoders
  JPEG::xEncoderSimple   m_EncoderSimple;
  JPEG::xDecoderSimple   m_DecoderSimple;
#if X_PMBB_HAS_JPEG_TURBO
  JPEG::xEncoderTurbo    m_EncoderTurbo;
  JPEG::xDecoderTurbo    m_DecoderTurbo;
#endif //X_PMBB_HAS_JPEG_TURBO
  JPEG::xAdvancedEncoder m_EncoderRDOQ;

  //data & stats
  std::vector<flt64V4> m_FramePSNR_YUV;
  std::vector<flt64V4> m_FramePSNR_RGB;
  std::vector<uint64 > m_FrameBits;

  flt64V4 m_AvgPSNR_YUV;
  flt64V4 m_AvgPSNR_RGB;
  flt64   m_AvgFrameBytes;
  flt64   m_Bitrate;
  flt64   m_BitsPerPixel;
  flt64   m_ComprRatio;

  tDuration m_Duration_LoadOrg = tDuration(0);
  tDuration m_DurationValidate = tDuration(0);
  tDuration m_Duration_RGB2YUV = tDuration(0);
  tDuration m_Duration__Encode = tDuration(0);
  tDuration m_DurationWriteBit = tDuration(0);
  tDuration m_Duration__Decode = tDuration(0);
  tDuration m_Duration_YUV2RGB = tDuration(0);
  tDuration m_DurationWriteRec = tDuration(0);
  tDuration m_DurationCalcPSNR = tDuration(0);
  
public:
  void        registerCmdParams   ();
  bool        loadConfiguration   (int argc, const char* argv[]);
  bool        readConfiguration   ();
  std::string formatConfiguration ();
  eRes        validateInputFiles  ();
  std::string formatWarnings      ();

  eRes        setupSeqAndBuffs ();
  eRes        ceaseSeqAndBuffs ();
  void        createProcessors ();
  eRes        processAllFrames ();

  eRes        validateFrames(int32 FrameIdx);
  void        cvtRGBtoYCbCr (int32 FrameIdx);
  void        cvtYCbCrToRGB (int32 FrameIdx);

  flt64V4     calcPicPSNR(const xPicP* Tst, const xPicP* Ref            );
  flt64       calcCmpPSNR(const xPicP* Tst, const xPicP* Ref, eCmp CmpId);

  flt64V4     calcPicPSNR(const xPicYUV* Tst, const xPicYUV* Ref            );
  flt64       calcCmpPSNR(const xPicYUV* Tst, const xPicYUV* Ref, eCmp CmpId);

  void        combineFrameStats();

  std::string formatResultsStdOut();
  std::string formatResultsFile();


public:
  const std::string& getErrorLog() { return m_ErrorLog; }
  int32 getVerboseLevel() { return m_VerboseLevel; }
};

//===============================================================================================================================================================================================================

} //end of namespace PMBB::JPEG
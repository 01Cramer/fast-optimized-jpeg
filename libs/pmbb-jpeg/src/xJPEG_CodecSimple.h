/*
    SPDX-FileCopyrightText: 2019-2023 Jakub Stankowski <jakub.stankowski@put.poznan.pl>
    SPDX-License-Identifier: BSD-3-Clause
*/

#pragma once
#include "xCommonDefJPEG.h"
#include "xJPEG_CodecCommon.h"
#include "xJFIF.h"
#include "xPicYUV.h"
#include "xJPEG_Quant.h"
#include "xJPEG_Entropy.h"
#include "xThreadPool.h"
#include <memory>

namespace PMBB_NAMESPACE::JPEG {

//=====================================================================================================================================================================================

class xCodecSimple : public xCodecImplCommon
{
protected:
  int32   m_Quality;

protected:
  xQuantizerSet m_Quant;
  xByteBuffer   m_EntropyBuffer;
  xByteBuffer*  m_ParallelEntropyBuffer;

//Profiling
protected:
  uint64 m_TotalPictureTicks   = 0;
  uint64 m_TotalSliceTicks     = 0;
  uint64 m_TotalMCUsTicks      = 0;
  uint64 m_TotalTransformTicks = 0;
  uint64 m_TotalQuantTicks     = 0;
  uint64 m_TotalScanTicks      = 0;
  uint64 m_TotalEntropyTicks   = 0;
  uint64 m_TotalStuffingTicks  = 0;

protected:
  void     xCreate ();
  void     xDestroy();

public:
  std::string formatAndResetStats(const std::string Prefix);
  
  xByteBuffer* getParallelEntropyBuffer() { return m_ParallelEntropyBuffer; }
};

//=============================================================================================================================================================================

class xEncoderSimple : public xCodecSimple
{
protected:
  //encoder behaviour
  bool    m_EmitAPP0      = true;
  bool    m_EmitQuantTabs = true;
  bool    m_EmitHuffTabs  = true;

protected:
  xEntropyEncoder        m_EntropyEnc;
  xEntropyEncoderDefault m_EntropyEncDefault;

public: 
  void   create () { xCreate (); }
  void   destroy() { xDestroy(); }       

  void   init  (int32V2 PictureSize, eCrF ChromaFormat, int32 Quality, int32 RestartInterval, bool EmitAPP0, bool EmitQuantTabs, bool EmitHuffmanTabs);
  void   encode(const xPicYUV* InputPicture, xByteBuffer* OutputBuffer);

protected:
  void   xEncodePicture(const xPicYUV* InputPicture, xByteBuffer* OutputBuffer);
  void   xEncodeSlice  (const xPicYUV* InputPicture, xByteBuffer* OutputBuffer, int32 MCU_IdxFirst, int32 MCU_IdxLast); //slice - a MCUs between begin, reset or end
  void   xEncodeMCU    (const uint16* CmpPtrV[], const int32 CmpStrideV[], int32 MCU_Idx);
  void   xEncodeBlock  (const uint16* SamplesOrg, eCmp CmpId);
};

//=============================================================================================================================================================================

class xDecoderSimple : public xCodecSimple
{
protected:
  xEntropyDecoder m_EntropyDec;
  xEntropyDecoder* m_ParallelEntropyDecoder = nullptr;

  std::shared_ptr<xThreadPool> m_ThreadPool;

public: 
  void   create () { xCreate (); }
  void   destroy() { xDestroy(); }   

  void   init   (int32V2 PictureSize, eCrF ChromaFormat, int32 Quality, int32 RestartInterval);
  void   initParallel(int32V2 PictureSize, eCrF ChromaFormat, int32 RestartInterval);
  bool   init   (xByteBuffer* InputBuffer);
  void   decode (xByteBuffer* InputBuffer, xPicYUV* OutputPicture); //assumes same parameters as previous valid one - does not parse headers

  xEntropyDecoder* getParallelEntropyDecoder() { return m_ParallelEntropyDecoder; }
  void passThreadPool(std::shared_ptr<xThreadPool> ThreadPool) { m_ThreadPool = ThreadPool; }
  
protected:
  void   xDecodePicture(xByteBuffer* InputBuffer, xPicYUV* OutputPicture);
  void   xDecodePictureParallel(xByteBuffer* InputBuffer, xPicYUV* OutputPicture);
  void   xDecodeSlice  (xByteBuffer* InputBuffer, xPicYUV* OutputPicture, int32 MCU_IdxFirst, int32 MCU_IdxLast); //slice - a MCUs between begin, reset or end
  void   xDecodeSliceParallel(xPicYUV* OutputPicture, int32 MCU_IdxFirst, int32 MCU_IdxLast, int32 SliceIdx);
  void   xDecodeMCU    (uint16* CmpPtrV[], const int32 CmpStrideV[], int32 MCU_Idx);
  void   xDecodeMCUParallel(uint16* CmpPtrV[], const int32 CmpStrideV[], int32 MCU_Idx, int32 SliceIdx);
  void   xDecodeBlock  (uint16* SamplesDec, eCmp CmpId);
  void   xDecodeBlockParallel(uint16* SamplesDec, eCmp CmpId, int32 SliceIdx);
};

//=====================================================================================================================================================================================

} //end of namespace PMBB::JPEG
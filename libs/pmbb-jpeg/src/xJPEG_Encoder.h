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
#include <array>
#include "xThreadPool.h"

namespace PMBB_NAMESPACE::JPEG {

//=====================================================================================================================================================================================

class xAdvancedEncoder : public xCodecImplCommon
{
public:
  using tDistBits = std::tuple<int64V4, int64V4>;

protected:
  int32 m_Quality;

  //encoder behaviour
  bool    m_EmitAPP0      = true;
  bool    m_EmitQuantTabs = true;
  bool    m_EmitHuffTabs  = true;
  //RDOQ
  bool    m_UseRDOQ           = false;
  bool    m_OptimizeLuma      = false;
  bool    m_OptimizeChroma    = false;  
  bool    m_ProcessZeroCoeffs = false;
  int32   m_NumBlockOptPasses = 0;
  flt64V4 m_Lambda            = { 1.0, 1.0, 1.0, 1.0 };
  int8   m_DoubleRDOQ = 0;
  //Huffman optimization
  bool m_OptimizeHuffTable = false;

  //Tools
  xQuantizerSet       m_QuantMain;
  xQuantizerSet       m_QuantAuxD;
  xQuantizerSet       m_QuantAuxI;
  xEntropyEncoder     m_EntropyEnc;
  xEntropyEncoder*    m_ParallelEntropyEnc = nullptr;
  xEntropyEstimator   m_EntropyEst;
  xHuffConvertedTable m_HuffConvTable[xJPEG_Constants::c_MaxHuffTabs];
  xHuffGeneratedTable m_HuffGenTable;
  
  std::shared_ptr<xThreadPool> m_ThreadPool;
 
  //Buffers
  xPicYUV* m_PicYCbCr444 = nullptr;
  xPicYUV* m_PicYCbCr4XX = nullptr;

  int16*  m_CmpCoeffsTransOrg[c_NC];
  int16*  m_CmpCoeffsTransRec[c_NC];
  int16*  m_CmpCoeffsScan    [c_NC];
  int16*  m_CmpCoeffsScanAux [c_NC];
  int16*  m_CmpCoeffsScanOpt [c_NC];
  int16*  m_CmpCoeffsScanOpt2 [c_NC];
  xPicYUV m_PicRec;

  int64V4* m_EstNumBitsSlice = nullptr;

  xByteBuffer  m_EntropyBuffer;
  xByteBuffer* m_SliceBuffer    = nullptr;
  xByteBuffer* m_TmpSliceBuffer = nullptr;

  //Profiling
  tDuration  m_TotalTransformTime = (tDuration)0;
  tDuration  m_TotalQuantScanTime = (tDuration)0;
  tDuration  m_TotalLambdaTime    = (tDuration)0;
  tDuration  m_TotalOptimizeTime  = (tDuration)0;
  tDuration  m_TotalEntropyTime   = (tDuration)0;
  tDuration  m_TotalStuffingTime  = (tDuration)0;

public:
  void   create (int32V2 PictureSize, eCrF ChromaFormat);
  void   destroy();

  void   initBaseMarkers();
  void   initQuant      (int32 Quality, eQTLa QuantTabLayout);
  void   initEntropy    (int32 RestartInterval);
  void   setMarkerEmit  (bool EmitAPP0, bool EmitQuantTabs, bool EmitHuffmanTabs);
  void   setHuffmanOptimization(bool OptimizeHuffman);
  void   setRDOQ        (bool OptimizeLuma, bool OptimizeChroma, bool ProcessZeroCoeffs, int32 NumBlockOptPasses, int8 DoubleRDOQ);
  
  void   encode(const xPicYUV* InputPicture, xByteBuffer* OutputBuffer);

  void  setThreadPool(int32 NumThreads, int32 QueueSize);
  
  std::shared_ptr<xThreadPool> getThreadPool(){ return m_ThreadPool; }
  xByteBuffer*     getTmpSliceBuffer    () { return m_TmpSliceBuffer; }
  xByteBuffer*     getSliceBuffer       () { return m_SliceBuffer; }
  int64V4*         getEstNumBitsSlice   () { return m_EstNumBitsSlice; }
  xEntropyEncoder* getParallelEntropyEnc() { return m_ParallelEntropyEnc; }
  bool getUseRDOQ() { return m_UseRDOQ; }
  xEntropyEstimator* getEntropyEstimator() { return &m_EntropyEst; }

  tDistBits calcDistBits(const xPicYUV* Picture);

  std::string formatAndResetStats(const std::string Prefix);

protected:
  void    xEncodePicture        (xByteBuffer* Buffer, const xPicYUV* Picture);
  void    xEncodePictureParallel(xByteBuffer* Buffer, const xPicYUV* Picture);
  
  int64V4 xCalcPicSSDs        (const xPicYUV* Tst, const xPicYUV* Ref);
  int64V4 xCalcPicSSDsParallel(const xPicYUV* Tst, const xPicYUV* Ref);

  void xFwdTransformPic        (int16* CoeffsTransV[], const xPicYUV* Picture);
  void xFwdTransformPicParallel(int16* CoeffsTransV[], const xPicYUV* Picture);
  void xFwdTransformMCU        (int16* CoeffsTransV[], const uint16* CmpPtrV[], const int32 CmpStrideV[], int32 MCU_Idx);
  void xFwdTransformMCURow     (int16* CoeffsTransV[], const uint16* CmpPtrV[], const int32 CmpStrideV[], int32 MCU_Row);
  void xInvTransformPic        (xPicYUV* Picture, const int16* CoeffsTransV[]);
  void xInvTransformPicParallel(xPicYUV* Picture, const int16* CoeffsTransV[]);
  void xInvTransformMCU        (uint16* CmpPtrV[], const int32 CmpStrideV[], const int16* CoeffsTransV[], int32 MCU_Idx);
  void xInvTransformMCURow     (uint16* CmpPtrV[], const int32 CmpStrideV[], const int16* CoeffsTransV[], int32 MCU_Row);

  void        xFwdQuantScanPic           (int16* CoeffScanV [], const int16* CoeffTransV[], const xQuantizerSet& Quant);
  void        xFwdQuantScanPicParallel   (int16* CoeffScanV[],  const int16* CoeffTransV[], const xQuantizerSet& Quant);
  static void xFwdQuantScanCmp           (int16* CoeffScan    , const int16* CoeffTrans   , int32 NumBlocks, const xQuantizer& Quant);
  void        xInvScanQuantPic           (int16* CoeffTransV[], const int16* CoeffScanV[] , const xQuantizerSet& Quant);
  void        xInvScanQuantPicParallel   (int16* CoeffTransV[], const int16* CoeffScanV[],  const xQuantizerSet& Quant);
  static void xInvScanQuantCmp           (int16* CoeffTrans   , const int16* CoeffScan    , int32 NumBlocks, const xQuantizer& Quant);

  int64V4 xHuffEstPic(const int16* CoeffsScanV[]);
  int64V4 xHuffEstPicParallel(const int16* CoeffsScanV[]);
  int64V4 xHuffEstSlc(const int16* CoeffsScanV[], int32 MCU_IdxFirst, int32 MCU_IdxLast);
  void xHuffEstSlcParallel(const int16* CoeffsScanV[], int32 MCU_IdxFirst, int32 MCU_IdxLast, int64V4* EstNumBitsSlice, int32 SliceIdx);
  void xHuffEstSlcParallelStateless(const int16* CoeffsScanV[], int32 MCU_IdxFirst, int32 MCU_IdxLast, int64V4* EstNumBitsSlice);
  int64V4 xHuffEstMCU(const int16* CoeffsScanV[], int32 MCU_Idx);
  int64V4 xHuffEstMCUParallel(const int16* CoeffsScanV[], int32 MCU_Idx, int32 SliceIdx);
  int64V4 xHuffEstMCUParallelStateless(const int16* CoeffsScanV[], int32 MCU_Idx);

  void   xOptimizePic(int16* OptCoeffsScanV[], const int16* CoeffsScanV[], const xPicYUV* Picture);
  void   xOptimizePicParallel(int16* OptCoeffsScanV[], const int16* CoeffsScanV[], const xPicYUV* Picture);
  void   xOptimizeSlc(int16* OptCoeffsScanV[], const int16* CoeffsScanV[], const xPicYUV* Picture, int32 MCU_IdxFirst, int32 MCU_IdxLast);
  void   xOptimizeSlcParallel(int16* OptCoeffsScanV[], const int16* CoeffsScanV[], const xPicYUV* Picture, int32 MCU_IdxFirst, int32 MCU_IdxLast);
  void   xOptimizeMCU(int16* OptCoeffsScanV[], const int16* CoeffsScanV[], const uint16* CmpPtrV[], const int32 CmpStrideV[], int32 MCU_Idx);
  void   xOptimizeMCUParallel(int16* OptCoeffsScanV[], const int16* CoeffsScanV[], const uint16* CmpPtrV[], const int32 CmpStrideV[], int32 MCU_Idx);
  void   xOptimizeBLK(int16* OptCoeffScan, const int16* CoeffsScan, const uint16* SamplesOrg, eCmp CmpId);
  void   xOptimizeBLKParallel(int16* OptCoeffScan, const int16* CoeffsScan, const uint16* SamplesOrg, eCmp CmpId, int32 BlockIdx);
  uint64 xCalcDistBLK(const int16* ScanCoeffs, const uint16* SamplesOrg, int32 QuantTabId);

  void xHuffEncPic        (xByteBuffer* OutputBuffer, const int16* CoeffsScanV[]);
  void xHuffEncPicParallel(xByteBuffer* OutputBuffer, const int16* CoeffsScanV[]);
  void xHuffEncSlc        (xByteBuffer* OutputBuffer, const int16* CoeffsScanV[], int32 MCU_IdxFirst, int32 MCU_IdxLast);
  void xHuffEncSlcParallel(int32 SliceIdx, const int16* CoeffsScanV[], int32 MCU_IdxFirst, int32 MCU_IdxLast);
  void xHuffEncMCU        (const int16* CoeffsScanV[], int32 MCU_Idx);
  void xHuffEncMCUParallel(int32 SliceIdx, const int16* CoeffsScanV[], int32 MCU_Idx);

  void xCountSymbolOccurrences   (const int16* CoeffsScanV[]);
  void xCountSymbolOccurrencesMCU(const int16* CoeffsScanV[], int32 MCU_Idx);
};

//=====================================================================================================================================================================================

} //end of namespace PMBB::JPEG
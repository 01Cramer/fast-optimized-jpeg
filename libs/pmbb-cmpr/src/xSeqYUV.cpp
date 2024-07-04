/*
    SPDX-FileCopyrightText: 2019-2023 Jakub Stankowski <jakub.stankowski@put.poznan.pl>
    SPDX-License-Identifier: BSD-3-Clause
*/

#include "xSeqYUV.h"
#include "xPixelOps.h"

namespace PMBB_NAMESPACE {

//===============================================================================================================================================================================================================

xSeq::tResult xSeqYUV::readFrame(xPicYUV* Pic)
{
  if(m_OpMode == eMode::Read && m_CurrFrameIdx >= m_NumOfFrames) { return eRetv::EndOfFile; }
  if(m_OpMode != eMode::Read) { return eRetv::Error; }
  if(!Pic->isCompatible(m_Size, m_BitDepth, m_ChromaFormat)) { return eRetv::WrongArg; }

  //read frame
  tResult Result = xBackendRead(m_Packed);
  if(!Result) { return Result; }

  //unpack frame
  bool Unpacked = xUnpackFrame(Pic);
  if(!Unpacked) { return eRetv::Error; }

  //update state
  m_CurrFrameIdx += 1;

  return eRetv::Success;
}
xSeq::tResult xSeqYUV::writeFrame(const xPicYUV* Pic)
{
  if(m_OpMode != eMode::Write && m_OpMode != eMode::Append) { return eRetv::Error; }
  if(!Pic->isCompatible(m_Size, m_BitDepth, m_ChromaFormat)) { return eRetv::WrongArg; }

  //pack frame
  bool Packed = xPackFrame(Pic);
  if(!Packed) { return eRetv::Error; }

  //write frame
  tResult Result = xBackendWrite(m_Packed);
  if(!Result) { return Result; }

  //update state
  m_NumOfFrames  += 1;
  m_CurrFrameIdx += 1;

  return eRetv::Success;
}

//---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------

bool xSeqYUV::xUnpackFrame(xPicYUV* Pic)
{
  assert(Pic->isCompatible(m_Size, m_BitDepth, m_ChromaFormat));

  const uint8* SrcPtr  = m_Packed;
  int32        NumCmps = Pic->getNumCmps();
  for(int32 c = 0; c < NumCmps; c++)
  {
    uint16* DstPtr     = Pic->getAddr  ((eCmp)c);
    const int32 Stride = Pic->getStride((eCmp)c);
    const int32 Width  = Pic->getWidth ((eCmp)c);
    const int32 Height = Pic->getHeight((eCmp)c);
    const int32 Offset = Width * Height * m_BytesPerSample;
    if(m_BytesPerSample == 1) { xPixelOps::Cvt (DstPtr, SrcPtr           , Stride, Width, Width, Height); }
    else                      { xPixelOps::Copy(DstPtr, (uint16*)(SrcPtr), Stride, Width, Width, Height); }
    SrcPtr += Offset;
  }

  return true;
}
bool xSeqYUV::xPackFrame(const xPicYUV* Pic)
{
  assert(Pic->isCompatible(m_Size, m_BitDepth, m_ChromaFormat));

  uint8* DstPtr  = m_Packed;
  int32  NumCmps = Pic->getNumCmps();
  for(int32 c = 0; c < NumCmps; c++)
  {
    const uint16* SrcPtr = Pic->getAddr  ((eCmp)c);
    const int32   Stride = Pic->getStride((eCmp)c);
    const int32   Width  = Pic->getWidth ((eCmp)c);
    const int32   Height = Pic->getHeight((eCmp)c);
    const int32   Offset = Width * Height * m_BytesPerSample;
    if(m_BytesPerSample == 1) { xPixelOps::Cvt (DstPtr           , SrcPtr, Width, Stride, Width, Height); }
    else                      { xPixelOps::Copy((uint16*)(DstPtr), SrcPtr, Width, Stride, Width, Height); }
    DstPtr += Offset;
  }

  return true;
}

//===============================================================================================================================================================================================================

} //end of namespace PMBB


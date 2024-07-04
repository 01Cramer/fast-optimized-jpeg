
/*
    SPDX-FileCopyrightText: 2019-2023 Jakub Stankowski <jakub.stankowski@put.poznan.pl>
    SPDX-License-Identifier: BSD-3-Clause
*/

#pragma once
#include "xSeq.h"
#include "xPicYUV.h"

namespace PMBB_NAMESPACE {

//===============================================================================================================================================================================================================

class xSeqYUV : public xSeq
{
public:
  using xSeq::xSeq; //inherit constructor

  tResult readFrame (xPicYUV* Pic);
  tResult writeFrame(const xPicYUV* Pic);

protected:
  bool xUnpackFrame(      xPicYUV* Pic);
  bool xPackFrame  (const xPicYUV* Pic);
};

//===============================================================================================================================================================================================================

} //end of namespace PMBB

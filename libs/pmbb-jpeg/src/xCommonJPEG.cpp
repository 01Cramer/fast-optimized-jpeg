/*
    SPDX-FileCopyrightText: 2019-2024 Jakub Stankowski <jakub.stankowski@put.poznan.pl>
    SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "xCommonDefJPEG.h"
#include "xString.h"

namespace PMBB_NAMESPACE::JPEG {

//=============================================================================================================================================================================

eQTLa xStrToQTLa(const std::string& QTLa)
{
  std::string QTLaU = xString::toUpper(QTLa);
  return QTLaU == "Default"  ? eQTLa::Default  :
         QTLaU == "Flat"     ? eQTLa::Flat     :
         QTLaU == "SemiFlat" ? eQTLa::SemiFlat :
                               eQTLa::INVALID  ;
}
std::string xQTLaToStr(eQTLa QTLa)
{
  return QTLa == eQTLa::Default  ? "Default"  :
         QTLa == eQTLa::Flat     ? "Flat"     :
         QTLa == eQTLa::SemiFlat ? "SemiFlat" :
                                   "INVALID"  ;
}

//=============================================================================================================================================================================

} //end of namespace PMBB::JPEG
#include "xJPEG_Huffman.h"
#include <queue>

namespace PMBB_NAMESPACE::JPEG {

//=============================================================================================================================================================================
// xHuffCommon
//=====================================================================================================================================================================================
bool xHuffCommon::xInitEncoderTables(uint32* HuffCode, uint8* HuffLen, const xJFIF::xHuffTable& HuffTable)
{
  const xJFIF::xHuffTable::tCodeL& TabCodeLengths = HuffTable.getCodeLengths();
  const xJFIF::tByteV&             TabCodeSymbols = HuffTable.getCodeSymbols();

  uint32 TmpCode[257];
  uint8  TmpLen [257];

  //generate lengths
  int32 NumLengths = xFillTmpLengths(TmpLen, TabCodeLengths);
  if(NumLengths == NOT_VALID) { return false; }

  //generate codes
  bool Result = xFillTmpCodes(TmpCode, TmpLen, NumLengths);
  if(!Result) { return false; }

  //writeout
  int32 TabLen = HuffTable.getClass() == xJFIF::xHuffTable::eHuffClass::DC ? 16 : 256;
  memset(HuffCode, 0, TabLen*sizeof(uint32));
  memset(HuffLen , 0, TabLen*sizeof(uint8 ));

  int32 MaxSymbol = HuffTable.isDC() ? 15 : 255;
  for (int32 p = 0; p < NumLengths; p++)
  {
    int32 idx = TabCodeSymbols[p];
    if(idx < 0 || idx > MaxSymbol || HuffLen[idx]) { return false; }
    HuffCode[idx] = TmpCode[p];
    HuffLen [idx] = TmpLen [p];
  }

  return true;
}
int32 xHuffCommon::xFillTmpLengths(uint8* Lenghts, const xJFIF::xHuffTable::tCodeL& TabCodeLengths)
{
  int32 p = 0;
  for(int32 l = 1; l <= 16; l++)
  {
    int32 i = TabCodeLengths[l - 1];
    if(i < 0 || p + i > 256) { return NOT_VALID; }
    while(i--) { Lenghts[p++] = (uint8)l; }
  }
  Lenghts[p] = 0;

  return p;
}
int32 xHuffCommon::xFillTmpCodes(uint32* Codes, const uint8* Lenghts, int32 /*NumLengths*/)
{
  uint32 Code = 0;
  uint32 si   = Lenghts[0];
  int32  p    = 0;
  while(Lenghts[p])
  {
    while(Lenghts[p] == si)
    {      
      Codes[p++] = Code;
      Code++;
    }
    if(Code >= ((uint32)1 << si)) { return false; }
    Code <<= 1;
    si++;
  }
  return true;
}
//=============================================================================================================================================================================
// xHuffConvertedTable
//=====================================================================================================================================================================================
void xHuffConvertedTable::initializeTables(const uint8* lengthTable, xJFIF::xHuffTable::eHuffClass isAC)
{
  int32 maxSymbol = (int8)isAC ? 255 : 15;

  std::array<byte, 32> tmpHuffLen = { 0 };
  for (int32 i = 0; i <= maxSymbol + 1; ++i) {
    int32 length = lengthTable[i];

    if (length > 0 && length <= maxSymbol + 1){
      tmpHuffLen[length - 1]++;
    }
  }

  // Procedure for limiting code lengths to 16 bits
  uint8 idx = 31;
  while (idx > 15)
  {
    if (tmpHuffLen[idx] == 0)
    {
      idx--;
      continue;
    }
    uint8  j = idx - 2;
    while (j > 0 && tmpHuffLen[j] == 0)
      j--;
    tmpHuffLen[idx] -= 2;
    tmpHuffLen[idx - 1]++;
    tmpHuffLen[j + 1] += 2;
    tmpHuffLen[j]--;
  }
  while (idx > 0 && tmpHuffLen[idx] == 0)
    idx--;

  tmpHuffLen[idx]--;


  std::copy(tmpHuffLen.begin(), tmpHuffLen.begin() + 16, m_HuffLen.begin());


  int32 NumLengths = 0;

  for (int32 i = 0; i < m_HuffLen.size(); ++i) {
    NumLengths += m_HuffLen[i];
    //fmt::print("m_HuffLen[{}] = {}\n", i, m_HuffLen[i]);
  }

  //for (int32 i = 0; i < tmpHuffLen.size(); ++i) {
  //  fmt::print("tmpHuffLen[{}] = {}\n", i, tmpHuffLen[i]);
  //}

  if (!(int8)isAC) {  

    std::vector<std::pair<uint16, uint16>> valueIndexPairs(16);

    for (uint16 i = 0; i < 16; ++i) {
      valueIndexPairs[i] = { lengthTable[i], i };
    }

    std::sort(valueIndexPairs.begin(), valueIndexPairs.end(),
      [](const std::pair<uint16_t, uint16>& a, const std::pair<uint16_t, uint16>& b) {
        if (a.first == 0 && b.first != 0) {
          return false;
        }
        else if (a.first != 0 && b.first == 0) {
          return true;
        }
        else {
          return a.first < b.first; // standard comparison for non-zero values
        }
      });

    uint16 count = 0;
    for (const auto& pair : valueIndexPairs) {
      if (count >= NumLengths) {
        break;
      }
      m_HuffCode.push_back(static_cast<byte>(pair.second));
      ++count;
    }

    //for (int32 i = 0; i < m_HuffCode.size(); ++i) {
    //  fmt::print("m_HuffCode[{}] = {:#04X}\n", i, m_HuffCode[i]);
    //}
  }
  else {
    std::vector<std::pair<uint16, uint16>> valueIndexPairs(256);

    for (uint16 i = 0; i < 256; ++i) {
      valueIndexPairs[i] = { lengthTable[i], i };
    }

    std::sort(valueIndexPairs.begin(), valueIndexPairs.end(),
      [](const std::pair<uint16_t, uint16>& a, const std::pair<uint16_t, uint16>& b) {
        if (a.first == 0 && b.first != 0) {
          return false; 
        }
        else if (a.first != 0 && b.first == 0) {
          return true; 
        }
        else {
          return a.first < b.first; // standard comparison for non-zero values
        }
      });


    uint16 count = 0;
    for (const auto& pair : valueIndexPairs) {
      if (count >= NumLengths) {
        break; 
      }
      m_HuffCode.push_back(static_cast<byte>(pair.second));
      ++count; 
    }

   /* for (int32 i = 0; i < m_HuffCode.size(); ++i) {
      fmt::print("m_HuffCode[{}] = {:#04X}\n", i, m_HuffCode[i]);
    }*/

  }
}

//=============================================================================================================================================================================
// xHuffDecoder
//=====================================================================================================================================================================================
bool xHuffDecoder::xInitTables(const xJFIF::xHuffTable& HuffTable)
{
  const xJFIF::xHuffTable::tCodeL& TabCodeLengths = HuffTable.getCodeLengths();
  const xJFIF::tByteV&               TabCodeSymbols = HuffTable.getCodeSymbols();

  uint32 TmpCode[257];
  uint8  TmpLen [257];

  //copy code symbols from HuffTable
  memset(m_CodeSymbols, 0, 256);
  memcpy(m_CodeSymbols, TabCodeSymbols.data(), TabCodeSymbols.size());

  //generate length
  int32 NumLengths = xFillTmpLengths(TmpLen, TabCodeLengths);
  if(NumLengths == NOT_VALID) { return false; }

  //generate codes
  bool Result = xFillTmpCodes(TmpCode, TmpLen, NumLengths);
  if(!Result) { return false; }

  {
    int32 p = 0;
    for(int32 l = 1; l <= 16; l++)
    {
      if(TabCodeLengths[l - 1])
      {
        m_ValOffset[l] = p - (int32)TmpCode[p];
        p += TabCodeLengths[l - 1];
        m_MaxCode[l] = TmpCode[p - 1];
      }
      else
      {
        m_MaxCode[l] = -1;
      }
    }
    m_ValOffset[17] = 0;
    m_MaxCode  [17] = 0xFFFFFL;
  }

#if X_PMBB_JPEG_MULTI_LEVEL_LOOKAHEAD
  for(int32 i = 0; i < (1 << c_LookAhead1st); i++)
  {
    m_Lookup1st[i] = (uint16)((c_LookAhead1st + 1) << c_LookAhead1st);
  }
  {
    int32 p = 0;
    for(int32 l = 1; l <= c_LookAhead1st; l++)
    {
      for(uint32 i = 1; i <= (int32)TabCodeLengths[l - 1]; i++, p++)
      {
        int32 LookBits = TmpCode[p] << (c_LookAhead1st - l);
        for(int32 ctr = 1 << (c_LookAhead1st - l); ctr > 0; ctr--)
        {
          m_Lookup1st[LookBits] = (l << c_LookAhead1st) | TabCodeSymbols[p];
          LookBits++;
        }
      }
    }
  }

  for(int32 i = 0; i < (1 << c_LookAhead2nd); i++)
  {
    m_Lookup2nd[i] = (uint32)((c_LookAhead2nd + 1) << c_LookAhead2nd);
  }
  {
    int32 p = 0;
    for(uint32 l = 1; l <= c_LookAhead2nd; l++)
    {
      for(int32 i = 1; i <= (int32)TabCodeLengths[l - 1]; i++, p++)
      {
        int32 LookBits = TmpCode[p] << (c_LookAhead2nd - l);
        for(int32 ctr = 1 << (c_LookAhead2nd - l); ctr > 0; ctr--)
        {
          m_Lookup2nd[LookBits] = ((l << c_LookAhead2nd) | TabCodeSymbols[p]);
          LookBits++;
        }
      }
    }
  }

#else

  for(int32 i = 0; i < (1 << c_LookAhead); i++)
  {
    m_Lookup[i] = (c_LookAhead + 1) << c_LookAhead;
  }
  {
    int32 p = 0;
    for(int32 l = 1; l <= c_LookAhead; l++)
    {
      for(int32 i = 1; i <= (int32)TabCodeLengths[l - 1]; i++, p++)
      {
        int32 LookBits = TmpCode[p] << (c_LookAhead - l);
        for(int32 ctr = 1 << (c_LookAhead - l); ctr > 0; ctr--)
        {
          m_Lookup[LookBits] = (l << c_LookAhead) | TabCodeSymbols[p];
          LookBits++;
        }
      }
    }
  }

#endif

  if (HuffTable.isDC())
  {
    for (int32 i = 0; i < NumLengths; i++)
    {
      int sym = TabCodeSymbols[i];
      if(sym < 0 || sym > 15) { return false; }
    }
  }

  return true;
}

//=============================================================================================================================================================================
// xHuffGeneratedTable
//=====================================================================================================================================================================================
void xHuffGeneratedTable::zeroTables() {
  std::memset(m_HuffLenLumaDC, 0, sizeof(m_HuffLenLumaDC));
  //std::memset(m_HuffCodeLumaDC, 0, sizeof(m_HuffCodeLumaDC));
  std::memset(m_HuffLenLumaAC, 0, sizeof(m_HuffLenLumaAC));
  //std::memset(m_HuffCodeLumaAC, 0, sizeof(m_HuffCodeLumaAC));
  std::memset(m_HuffLenChromaDC, 0, sizeof(m_HuffLenChromaDC));
  //std::memset(m_HuffCodeChromaDC, 0, sizeof(m_HuffCodeChromaDC));
  std::memset(m_HuffLenChromaAC, 0, sizeof(m_HuffLenChromaAC));
  //std::memset(m_HuffCodeChromaAC, 0, sizeof(m_HuffCodeChromaAC));
}

void xHuffGeneratedTable::findHuffmanCodeSizes(HuffmanNode* node, uint8 length, uint8* lengths) {
  if (node == nullptr) return;

  if (node->left == nullptr && node->right == nullptr) {
    lengths[node->symbol] = length;
  }
  else {
    findHuffmanCodeSizes(node->left, length + 1, lengths);
    findHuffmanCodeSizes(node->right, length + 1, lengths);
  }
}

void xHuffGeneratedTable::buildHuffmanTree(const uint32* symbolCounts, int32 size, uint8 huffClass, uint8 cmp) {
  using NodePtr = HuffmanNode*;
  auto compare = [](const NodePtr& lhs, const NodePtr& rhs) {   // Comparison functor for pointers to HuffmanNode
    if (lhs->frequency == rhs->frequency) {
      return lhs->symbol < rhs->symbol; // Choose the node with the larger `i` (symbol) when frequencies are equal
    }
    return lhs->frequency > rhs->frequency;
    };

  std::priority_queue<NodePtr, std::vector<NodePtr>, decltype(compare)> minHeap(compare);

  minHeap.push(new HuffmanNode(uint32(size), uint64(1)));
  for (int i = 0; i < size; ++i) {
    if (symbolCounts[i] > 0) {
      minHeap.push(new HuffmanNode(i, symbolCounts[i]));
    }
  }

  while (minHeap.size() > 1) {
    NodePtr right = minHeap.top(); minHeap.pop();
    NodePtr left = minHeap.top(); minHeap.pop();

    NodePtr combinedNode = new HuffmanNode(-1, left->frequency + right->frequency);
    combinedNode->left = left;
    combinedNode->right = right;

    minHeap.push(combinedNode);
  }

  m_Root = minHeap.top();

  if (cmp == 0) { // Luma
    if (huffClass == 0) { // DC
      findHuffmanCodeSizes(m_Root, 0, m_HuffLenLumaDC);
    }
    else { // AC
      findHuffmanCodeSizes(m_Root, 0, m_HuffLenLumaAC);
    }
  }
  else { // Chroma
    if (huffClass == 0) { // DC
      findHuffmanCodeSizes(m_Root, 0, m_HuffLenChromaDC);
    }
    else { // AC
      findHuffmanCodeSizes(m_Root, 0, m_HuffLenChromaAC);
    }
  }
}

void xHuffGeneratedTable::deleteHuffmanNodesHelper(HuffmanNode* node) {
  if (node == nullptr) return;

  deleteHuffmanNodesHelper(node->left);
  deleteHuffmanNodesHelper(node->right);

  delete node;
}

void xHuffGeneratedTable::deleteHuffmanNodes() {
  deleteHuffmanNodesHelper(m_Root);
  m_Root = nullptr;
}

void xHuffGeneratedTable::PrintHuffmanLenTables() const {

  fmt::print("Luma DC Lengths:\n");
  for (size_t i = 0; i < xJPEG_Constants::c_MaxNumCodeSymbolsDC + 1; ++i) {
    fmt::print("{} ", m_HuffLenLumaDC[i]);
  }
  fmt::print("\n");

  //fmt::print("Luma DC Codes (hex):\n");
  //for (size_t i = 0; i < xJPEG_Constants::c_MaxNumCodeSymbolsDC; ++i) {
  //  fmt::print("{:04X} ", m_HuffCodeLumaDC[i]);
  //}
  //fmt::print("\n");

  fmt::print("Chroma DC Lengths:\n");
  for (size_t i = 0; i < xJPEG_Constants::c_MaxNumCodeSymbolsDC + 1; ++i) {
    fmt::print("{} ", m_HuffLenChromaDC[i]);
  }
  fmt::print("\n");

  //fmt::print("Chroma DC Codes (hex):\n");
  //for (size_t i = 0; i < xJPEG_Constants::c_MaxNumCodeSymbolsDC; ++i) {
  //  fmt::print("{:04X} ", m_HuffCodeChromaDC[i]);
  //}
  //fmt::print("\n");

  fmt::print("Luma AC Lengths:\n");
  for (size_t i = 0; i < xJPEG_Constants::c_MaxNumCodeSymbolsAC + 1; ++i) {
    fmt::print("{:4} ", m_HuffLenLumaAC[i]);
    if ((i + 1) % 16 == 0) {
      fmt::print("\n");
    }
  }
  fmt::print("\n");

  //fmt::print("Luma AC Codes (hex):\n");
  //for (size_t i = 0; i < xJPEG_Constants::c_MaxNumCodeSymbolsAC; ++i) {
  //  fmt::print("{:04X} ", m_HuffCodeLumaAC[i]);
  //  if ((i + 1) % 16 == 0) {
  //    fmt::print("\n");
  //  }
  //}
  //fmt::print("\n");

  fmt::print("Chroma AC Lengths:\n");
  for (size_t i = 0; i < xJPEG_Constants::c_MaxNumCodeSymbolsAC + 1; ++i) {
    fmt::print("{:4} ", m_HuffLenChromaAC[i]);
    if ((i + 1) % 16 == 0) {
      fmt::print("\n");
    }
  }
  fmt::print("\n");

  //fmt::print("Chroma AC Codes (hex):\n");
  //for (size_t i = 0; i < xJPEG_Constants::c_MaxNumCodeSymbolsAC; ++i) {
  //  fmt::print("{:04X} ", m_HuffCodeChromaAC[i]);
  //  if ((i + 1) % 16 == 0) {
  //    fmt::print("\n");
  //  }
  //}
  //fmt::print("\n");
}

//=====================================================================================================================================================================================

} //end of namespace PMBB::JPEG
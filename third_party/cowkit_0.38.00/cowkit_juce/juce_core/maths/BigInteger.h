/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_juce: things JUCE has and Qt does not, written from scratch. Class and function names
 * follow JUCE (Raw Material Software) so that ported code keeps its call sites; no JUCE code is used.
 * This file uses only the C++ standard library.
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat | Spotify: ... | ASOT 1251: ...
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software
 * and associated documentation files, to deal in the software without restriction, subject to
 * the conditions in LICENSE. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND.
 */

#pragma once

#include <algorithm>
#include <cstdint>
#include <vector>

namespace cowkit::juce {

  // 0.35.0 (the audio devices' channel sets): JUCE's BigInteger as a set of bits, the functions those use.
  // Bits past the last one set read as 0; two numbers are equal when the same bits are set (JUCE's compare
  // ignores how much room each has). No arithmetic, no negative numbers.
  class BigInteger {
    public:
      BigInteger() = default;

      bool operator[](int bit) const noexcept {
        if (bit < 0)
          return false;
        size_t word = static_cast<size_t>(bit) / 32;
        return word < words_.size() && ((words_[word] >> (static_cast<unsigned>(bit) % 32)) & 1u) != 0;
      }

      BigInteger& setBit(int bit) {
        if (bit < 0)
          return *this;
        size_t word = static_cast<size_t>(bit) / 32;
        if (word >= words_.size())
          words_.resize(word + 1, 0u);
        words_[word] |= 1u << (static_cast<unsigned>(bit) % 32);
        return *this;
      }

      BigInteger& setBit(int bit, bool should_be_set) {
        return should_be_set ? setBit(bit) : clearBit(bit);
      }

      BigInteger& clearBit(int bit) noexcept {
        if (bit < 0)
          return *this;
        size_t word = static_cast<size_t>(bit) / 32;
        if (word < words_.size())
          words_[word] &= ~(1u << (static_cast<unsigned>(bit) % 32));
        return *this;
      }

      // (JUCE: a negative start is taken as 0, the count shortened by as much)
      BigInteger& setRange(int start_bit, int num_bits, bool should_be_set) {
        if (start_bit < 0) {
          num_bits += start_bit;
          start_bit = 0;
        }
        for (int i = 0; i < num_bits; ++i)
          setBit(start_bit + i, should_be_set);
        return *this;
      }

      BigInteger& clear() noexcept {
        words_.clear();
        return *this;
      }

      bool isZero() const noexcept { return getHighestBit() < 0; }

      int countNumberOfSetBits() const noexcept {
        int count = 0;
        for (std::uint32_t word : words_) {
          for (; word != 0; word &= word - 1)
            ++count;
        }
        return count;
      }

      // (0.36.0) the first set bit at or after start_index, -1 when none is
      int findNextSetBit(int start_index) const noexcept {
        int highest = getHighestBit();
        for (int bit = std::max(0, start_index); bit <= highest; ++bit) {
          if ((*this)[bit])
            return bit;
        }
        return -1;
      }

      // -1 when none is set
      int getHighestBit() const noexcept {
        for (size_t w = words_.size(); w-- > 0;) {
          if (words_[w] != 0) {
            for (int b = 31; b >= 0; --b) {
              if ((words_[w] >> b) & 1u)
                return static_cast<int>(w * 32) + b;
            }
          }
        }
        return -1;
      }

      bool operator==(const BigInteger& other) const noexcept {
        size_t longest = words_.size() > other.words_.size() ? words_.size() : other.words_.size();
        for (size_t w = 0; w < longest; ++w) {
          std::uint32_t mine = w < words_.size() ? words_[w] : 0u;
          std::uint32_t theirs = w < other.words_.size() ? other.words_[w] : 0u;
          if (mine != theirs)
            return false;
        }
        return true;
      }
      bool operator!=(const BigInteger& other) const noexcept { return !(*this == other); }

    private:
      std::vector<std::uint32_t> words_;
  };

} // namespace cowkit::juce

/**
 * Copyright (c) 2018-2020 Inria
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met: redistributions of source code must retain the above copyright
 * notice, this list of conditions and the following disclaimer;
 * redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the
 * documentation and/or other materials provided with the distribution;
 * neither the name of the copyright holders nor the names of its
 * contributors may be used to endorse or promote products derived from
 * this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/**
 * @file
 * Declaration of a Least Recently Used replacement policy.
 * The victim is chosen using the last touch timestamp.
 */

#ifndef __MEM_CACHE_REPLACEMENT_POLICIES_EAF_RP_HH__
#define __MEM_CACHE_REPLACEMENT_POLICIES_EAF_RP_HH__

#include "base/random.hh"
#include "mem/cache/replacement_policies/base.hh"

namespace gem5
{

struct EAFRPParams;

namespace replacement_policy
{

class BloomFilter {
    private:
        std::vector<bool> bits;
        size_t numBits;
        size_t numHashFunctions;
        size_t numEntries;

        size_t hash(uint64_t loc, size_t seed) const {
            size_t h1 = std::hash<uint64_t>{}(loc);
            size_t h2 = std::hash<size_t>{}(h1 ^ seed);
            return (h1 + seed * h2) % numBits;
        }

    public:
        BloomFilter(size_t bits, size_t hashes)
            : bits(bits, false), numBits(bits), numHashFunctions(hashes), numEntries(0) {}

        void insert(size_t addr) {
            for (size_t i = 0; i < numHashFunctions; ++i)
                bits[hash(addr, i)] = true;
            numEntries++;
        }

        bool contains(size_t addr) const {
            for (size_t i = 0; i < numHashFunctions; ++i)
                if (!bits[hash(addr, i)]) 
                    return false;
            return true;
        }
        void clear() {
            for (int i = 0; i < numBits; i++) {
                bits[i] = false;
            }
            numEntries = 0;
        }
        bool full() const {
            if (numEntries >= numBits)
                return true;
            else
                return false;
        }
};

class EAF : public Base
{
  protected:
    /** EAF-specific implementation of replacement data. */
    struct EAFReplData : ReplacementData
    {
        /** Tick on which the entry was last touched. */
        Tick lastTouchTick;
        size_t addr;

        /**
         * Default constructor. Invalidate data.
         */
        EAFReplData() : lastTouchTick(0), addr(0) {}
    };
    
    const unsigned btp;
    BloomFilter eaf_bf;
    mutable Random::RandomPtr rng = Random::genRandom();

  public:
    typedef EAFRPParams Params;
    EAF(const Params &p);
    ~EAF() = default;

    /**
     * Invalidate replacement data to set it as the next probable victim.
     * Sets its last touch tick as the starting tick.
     *
     * @param replacement_data Replacement data to be invalidated.
     */
    void invalidate(const std::shared_ptr<ReplacementData>& replacement_data)
                                                                    override;

    /**
     * Touch an entry to update its replacement data.
     * Sets its last touch tick as the current tick.
     *
     * @param replacement_data Replacement data to be touched.
     */
    void touch(const std::shared_ptr<ReplacementData>& replacement_data, PacketPtr pkt)
                                                                     override;
    void touch(const std::shared_ptr<ReplacementData>& replacement_data) const
                                                                     override;

    /**
     * Reset replacement data. Used when an entry is inserted.
     * Sets its last touch tick as the current tick.
     *
     * @param replacement_data Replacement data to be reset.
     */
    void reset(const std::shared_ptr<ReplacementData>& replacement_data, PacketPtr pkt)
                                                                     override;
    void reset(const std::shared_ptr<ReplacementData>& replacement_data) const
                                                                     override;


    /**
     * Find replacement victim using EAF timestamps.
     *
     * @param candidates Replacement candidates, selected by indexing policy.
     * @return Replacement entry to be replaced.
     */
    ReplaceableEntry* getVictim(const ReplacementCandidates& candidates) const
                                                                     override;

    /**
     * Instantiate a replacement data entry.
     *
     * @return A shared pointer to the new replacement data.
     */
    std::shared_ptr<ReplacementData> instantiateEntry() override;
};

} // namespace replacement_policy
} // namespace gem5

#endif // __MEM_CACHE_REPLACEMENT_POLICIES_EAF_RP_HH__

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

#include "mem/cache/replacement_policies/eaf_rp.hh"

#include <cassert>
#include <memory>

#include "params/EAFRP.hh"
#include "sim/cur_tick.hh"

namespace gem5
{

namespace replacement_policy
{

EAF::EAF(const Params &p)
  : Base(p), btp(p.btp), eaf_bf(p.bits, p.hashes)
{
}

void
EAF::invalidate(const std::shared_ptr<ReplacementData>& replacement_data)
{
    // Reset last touch timestamp
    std::static_pointer_cast<EAFReplData>(
        replacement_data)->lastTouchTick = Tick(0);
    std::static_pointer_cast<EAFReplData>(
        replacement_data)->addr = -1;

    if (eaf_bf.full()) {
        eaf_bf.clear();
    }
    else {
        eaf_bf.insert(std::static_pointer_cast<EAFReplData>(replacement_data)->addr);
    }
    
}

void
EAF::touch(const std::shared_ptr<ReplacementData>& replacement_data, const PacketPtr pkt)
{
    // Update last touch timestamp
    std::static_pointer_cast<EAFReplData>(
        replacement_data)->lastTouchTick = curTick();
    std::static_pointer_cast<EAFReplData>(
        replacement_data)->addr= pkt->getAddr();
}
void
EAF::touch(const std::shared_ptr<ReplacementData>& replacement_data) const
{
    panic("WAHHHHHHHHHHHHHH");
}

void
EAF::reset(const std::shared_ptr<ReplacementData>& replacement_data, const PacketPtr pkt)
{
    // Set last touch timestamp
    std::shared_ptr<EAFReplData> casted_replacement_data =
        std::static_pointer_cast<EAFReplData>(replacement_data);

    // if EAF contains replacement_data then MRU, else BIP
    if (casted_replacement_data->addr != -1 && eaf_bf.contains(casted_replacement_data->addr)) {
        casted_replacement_data->lastTouchTick = curTick();
        casted_replacement_data->addr = pkt->getAddr();
    }
    // Entries are inserted as MRU if lower than btp, EAF otherwise
    else if (rng->random<unsigned>(1, 100) <= btp) {
        casted_replacement_data->lastTouchTick = curTick();
        casted_replacement_data->addr = pkt->getAddr();
    }
    else {
        // Make their timestamps as old as possible, so that they become EAF
        casted_replacement_data->lastTouchTick = 1;
        casted_replacement_data->addr = pkt->getAddr();
    }
}

void
EAF::reset(const std::shared_ptr<ReplacementData>& replacement_data) const
{
    panic("WAHHHHHHHHHHHHHHHH");
}
ReplaceableEntry*
EAF::getVictim(const ReplacementCandidates& candidates) const
{
    // There must be at least one replacement candidate
    assert(candidates.size() > 0);

    // Visit all candidates to find victim
    ReplaceableEntry* victim = candidates[0];
    for (const auto& candidate : candidates) {
        // Update victim entry if necessary
        if (std::static_pointer_cast<EAFReplData>(
                    candidate->replacementData)->lastTouchTick <
                std::static_pointer_cast<EAFReplData>(
                    victim->replacementData)->lastTouchTick) {
            victim = candidate;
        }
    }
    

    return victim;
}

std::shared_ptr<ReplacementData>
EAF::instantiateEntry()
{
    return std::shared_ptr<ReplacementData>(new EAFReplData());
}

} // namespace replacement_policy
} // namespace gem5

// Copyright (c) 2013 Austin T. Clements. All rights reserved.
// Use of this source code is governed by an MIT license
// that can be found in the LICENSE file.

#include "internal.hh"

using namespace std;

DWARFPP_BEGIN_NAMESPACE

rangelist::rangelist(const std::shared_ptr<section> &sec, section_offset off,
                     unsigned cu_addr_size, taddr cu_low_pc)
        : rangelist(sec, off, cu_addr_size, cu_low_pc, nullptr, 0)
{
}

rangelist::rangelist(const std::shared_ptr<section> &sec, section_offset off,
                     unsigned cu_addr_size, taddr cu_low_pc,
                     const std::shared_ptr<section> &addr_sec,
                     section_offset addr_base)
        : sec(sec->slice(off, ~0, format::unknown, cu_addr_size)),
          base_addr(cu_low_pc)
{
        this->sec->addr_sec = addr_sec;
        this->sec->addr_base = addr_base;
}

rangelist::rangelist(const initializer_list<pair<taddr, taddr> > &ranges)
{
        synthetic.reserve(ranges.size() * 2 + 2);
        for (auto &range : ranges) {
                synthetic.push_back(range.first);
                synthetic.push_back(range.second);
        }
        synthetic.push_back(0);
        synthetic.push_back(0);

        sec = make_shared<section>(
                section_type::ranges, (const char*)synthetic.data(),
                synthetic.size() * sizeof(taddr),
                native_order(), format::unknown, sizeof(taddr));

        base_addr = 0;
}

rangelist::iterator
rangelist::begin() const
{
        if (sec)
                return iterator(sec, base_addr);
        return end();
}

rangelist::iterator
rangelist::end() const
{
        return iterator();
}

bool
rangelist::contains(taddr addr) const
{
        for (auto ent : *this)
                if (ent.contains(addr))
                        return true;
        return false;
}

rangelist::iterator::iterator(const std::shared_ptr<section> &sec, taddr base_addr)
        : sec(sec), base_addr(base_addr), pos(0)
{
        // Read in the first entry
        ++(*this);
}

taddr
rangelist::iterator::read_indexed_address(uint64_t index) const
{
        if (!sec->addr_sec)
                throw format_error(
                        "indexed range-list address used without .debug_addr");
        if (sec->addr_sec->segment_selector_size != 0)
                throw format_error(
                        "segmented .debug_addr tables are not supported");
        if (sec->addr_sec->addr_size == 0 ||
            sec->addr_base > sec->addr_sec->size() ||
            index >= (sec->addr_sec->size() - sec->addr_base) /
                             sec->addr_sec->addr_size)
                throw format_error("range-list address index out of bounds");

        cursor cur(
                sec->addr_sec,
                sec->addr_base + index * sec->addr_sec->addr_size);
        return cur.address();
}

rangelist::iterator &
rangelist::iterator::operator++()
{
        if (sec->type == section_type::rnglists) {
                if (sec->segment_selector_size != 0)
                        throw format_error(
                                "segmented range lists are not supported");

                // DWARF5 Section 2.17.3
                cursor cur(sec, pos);
                while (true) {
                        auto opcode = (DW_RLE)cur.fixed<ubyte>();
                        switch (opcode) {
                        case DW_RLE::end_of_list:
                                sec.reset();
                                pos = 0;
                                return *this;

                        case DW_RLE::base_addressx:
                                base_addr = read_indexed_address(cur.uleb128());
                                break;

                        case DW_RLE::startx_endx:
                                entry.low = read_indexed_address(cur.uleb128());
                                entry.high = read_indexed_address(cur.uleb128());
                                pos = cur.get_section_offset();
                                return *this;

                        case DW_RLE::startx_length:
                                entry.low = read_indexed_address(cur.uleb128());
                                entry.high = entry.low + cur.uleb128();
                                pos = cur.get_section_offset();
                                return *this;

                        case DW_RLE::offset_pair:
                                entry.low = base_addr + cur.uleb128();
                                entry.high = base_addr + cur.uleb128();
                                pos = cur.get_section_offset();
                                return *this;

                        case DW_RLE::base_address:
                                base_addr = cur.address();
                                break;

                        case DW_RLE::start_end:
                                entry.low = cur.address();
                                entry.high = cur.address();
                                pos = cur.get_section_offset();
                                return *this;

                        case DW_RLE::start_length:
                                entry.low = cur.address();
                                entry.high = entry.low + cur.uleb128();
                                pos = cur.get_section_offset();
                                return *this;

                        default:
                                throw format_error("unknown DW_RLE opcode " + std::to_string((int)opcode));
                        }
                }
        }

        // DWARF4 section 2.17.3
        taddr largest_offset = ~(taddr)0;
        if (sec->addr_size < sizeof(taddr))
                largest_offset += 1 << (8 * sec->addr_size);

        // Read in entries until we reach a regular entry of an
        // end-of-list.  Note that pos points to the beginning of the
        // entry *following* the current entry, so that's where we
        // start.
        cursor cur(sec, pos);
        while (true) {
                entry.low = cur.address();
                entry.high = cur.address();

                if (entry.low == 0 && entry.high == 0) {
                        // End of list
                        sec.reset();
                        pos = 0;
                        break;
                } else if (entry.low == largest_offset) {
                        // Base address change
                        base_addr = entry.high;
                } else {
                        // Regular entry.  Adjust by base address.
                        entry.low += base_addr;
                        entry.high += base_addr;
                        pos = cur.get_section_offset();
                        break;
                }
        }

        return *this;
}

DWARFPP_END_NAMESPACE

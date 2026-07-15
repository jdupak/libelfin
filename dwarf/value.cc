// Copyright (c) 2013 Austin T. Clements. All rights reserved.
// Use of this source code is governed by an MIT license
// that can be found in the LICENSE file.

#include "internal.hh"

#include <cstring>

using namespace std;

DWARFPP_BEGIN_NAMESPACE

static section_offset
indexed_list_offset(const unit *cu, section_type type,
                    section_offset offsets_base, uint64_t index)
{
        auto sec = cu->get_dwarf().get_section(type);
        const format fmt = cu->data()->fmt;
        const section_offset header_size =
                fmt == format::dwarf64 ? 20 : 12;
        const unsigned offset_size = fmt == format::dwarf64 ? 8 : 4;

        if (offsets_base < header_size)
                throw format_error("invalid indexed list table base");

        const section_offset contribution_offset = offsets_base - header_size;
        if (contribution_offset >= sec->size())
                throw format_error("indexed list table is out of bounds");
        cursor contribution_cur(sec, contribution_offset);
        auto contribution = contribution_cur.subsection();
        cursor header(contribution);
        header.skip_initial_length();

        if (contribution->fmt != fmt)
                throw format_error("indexed list table format mismatch");
        if (header.fixed<uhalf>() != 5)
                throw format_error("indexed list table is not DWARF5");
        header.fixed<ubyte>();
        header.fixed<ubyte>();
        uint32_t offset_count = header.fixed<uint32_t>();

        if (header.get_section_offset() != header_size ||
            contribution_offset + header_size != offsets_base)
                throw format_error("invalid indexed list table header");
        if (index >= offset_count)
                throw format_error("indexed list offset out of bounds");
        if (offset_count >
            (contribution->size() - header.get_section_offset()) / offset_size)
                throw format_error(
                        "indexed list offset table exceeds contribution");

        cursor offset_cur(
                contribution,
                header.get_section_offset() + index * offset_size);
        section_offset relative_offset = offset_size == 4
                ? offset_cur.fixed<uint32_t>()
                : offset_cur.fixed<uint64_t>();
        section_offset table_size = offset_count * offset_size;
        section_offset bytes_after_base =
                contribution->size() - header.get_section_offset();
        if (relative_offset < table_size ||
            relative_offset >= bytes_after_base)
                throw format_error(
                        "indexed list offset is outside contribution");
        return offsets_base + relative_offset;
}

static shared_ptr<section>
address_table(const unit *cu, section_offset entries_base)
{
        auto sec = cu->get_dwarf().get_section(section_type::addr);
        const format fmt = cu->data()->fmt;
        const section_offset header_size =
                fmt == format::dwarf64 ? 16 : 8;

        if (entries_base < header_size)
                throw format_error("invalid address table base");

        const section_offset contribution_offset = entries_base - header_size;
        if (contribution_offset >= sec->size())
                throw format_error("address table is out of bounds");
        cursor contribution_cur(sec, contribution_offset);
        auto contribution = contribution_cur.subsection();
        cursor header(contribution);
        header.skip_initial_length();

        if (contribution->fmt != fmt)
                throw format_error("address table format mismatch");
        if (header.fixed<uhalf>() != 5)
                throw format_error("address table is not DWARF5");
        unsigned addr_size = header.fixed<ubyte>();
        unsigned segment_selector_size = header.fixed<ubyte>();
        if (header.get_section_offset() != header_size ||
            contribution_offset + header_size != entries_base)
                throw format_error("invalid address table header");
        if (addr_size != 1 && addr_size != 2 &&
            addr_size != 4 && addr_size != 8)
                throw format_error("unsupported address table address size");

        auto sized = sec->slice(
                0, contribution_offset + contribution->size(),
                fmt, addr_size);
        sized->segment_selector_size = segment_selector_size;
        return sized;
}

static shared_ptr<section>
range_list_table(const unit *cu, section_offset list_offset)
{
        auto sec = cu->get_dwarf().get_section(section_type::rnglists);
        section_offset contribution_offset = 0;

        while (contribution_offset < sec->size()) {
                cursor contribution_cur(sec, contribution_offset);
                auto contribution = contribution_cur.subsection();
                cursor header(contribution);
                header.skip_initial_length();

                if (header.fixed<uhalf>() != 5)
                        throw format_error("range list table is not DWARF5");
                unsigned addr_size = header.fixed<ubyte>();
                unsigned segment_selector_size = header.fixed<ubyte>();
                uint32_t offset_count = header.fixed<uint32_t>();
                unsigned offset_size =
                        contribution->fmt == format::dwarf64 ? 8 : 4;
                if (offset_count >
                    (contribution->size() - header.get_section_offset()) /
                            offset_size)
                        throw format_error(
                                "range list offset table exceeds contribution");
                section_offset lists_begin =
                        contribution_offset +
                        header.get_section_offset() +
                        offset_count * offset_size;
                section_offset contribution_end =
                        contribution_offset + contribution->size();

                if (list_offset >= lists_begin &&
                    list_offset < contribution_end) {
                        if (addr_size != 1 && addr_size != 2 &&
                            addr_size != 4 && addr_size != 8)
                                throw format_error(
                                        "unsupported range list address size");
                        if (segment_selector_size != 0)
                                throw format_error(
                                        "segmented range lists are not supported");

                        auto table = sec->slice(
                                0, contribution_end,
                                contribution->fmt, addr_size);
                        table->segment_selector_size =
                                segment_selector_size;
                        return table;
                }

                contribution_offset = contribution_end;
        }

        throw format_error("range list offset is outside all contributions");
}

value::value(const unit *cu,
             DW_AT name, DW_FORM form, type typ, section_offset offset, int64_t implicit_val)
        : cu(cu), form(form), typ(typ), offset(offset), m_implicit_val(implicit_val) {
        if (form == DW_FORM::indirect)
                resolve_indirect(name);
}

section_offset
value::get_section_offset() const
{
        return cu->get_section_offset() + offset;
}

taddr
value::as_address() const
{
        if (form == DW_FORM::addr) {
                cursor cur(cu->data(), offset);
                return cur.address();
        }

        if (form == DW_FORM::addrx || form == DW_FORM::addrx1 || 
            form == DW_FORM::addrx2 || form == DW_FORM::addrx3 || 
            form == DW_FORM::addrx4) {
                
                cursor cur(cu->data(), offset);
                uint64_t index;
                if (form == DW_FORM::addrx) index = cur.uleb128();
                else if (form == DW_FORM::addrx1) index = cur.fixed<uint8_t>();
                else if (form == DW_FORM::addrx2) index = cur.fixed<uint16_t>();
                else if (form == DW_FORM::addrx3) {
                        uint32_t v = cur.fixed<uint8_t>();
                        v |= cur.fixed<uint8_t>() << 8;
                        v |= cur.fixed<uint8_t>() << 16;
                        index = v;
                }
                else index = cur.fixed<uint32_t>();

                die d = cu->root();
                if (!d.has(DW_AT::addr_base))
                        throw format_error("DW_FORM_addrx used without DW_AT_addr_base");
                section_offset base = d[DW_AT::addr_base].as_sec_offset();

                auto addr_sec = address_table(cu, base);
                if (addr_sec->segment_selector_size != 0)
                        throw format_error(
                                "segmented .debug_addr tables are not supported");
                if (base > addr_sec->size() ||
                    index >= (addr_sec->size() - base) / addr_sec->addr_size)
                        throw format_error("address index out of bounds");

                cursor acur(
                        addr_sec, base + index * addr_sec->addr_size);
                return acur.address();
        }

        throw value_type_mismatch("cannot read " + to_string(typ) + " as address");
}

const void *
value::as_block(size_t *size_out) const
{
        // XXX Blocks can contain all sorts of things, including
        // references, which couldn't be resolved by callers in the
        // current minimal API.
        cursor cur(cu->data(), offset);
        switch (form) {
        case DW_FORM::block1:
                *size_out = cur.fixed<uint8_t>();
                break;
        case DW_FORM::block2:
                *size_out = cur.fixed<uint16_t>();
                break;
        case DW_FORM::block4:
                *size_out = cur.fixed<uint32_t>();
                break;
        case DW_FORM::block:
        case DW_FORM::exprloc:
                *size_out = cur.uleb128();
                break;
        default:
                throw value_type_mismatch("cannot read " + to_string(typ) + " as block");
        }
        cur.ensure(*size_out);
        return cur.pos;
}

uint64_t
value::as_uconstant() const
{
        cursor cur(cu->data(), offset);
        switch (form) {
        case DW_FORM::data1:
                return cur.fixed<uint8_t>();
        case DW_FORM::data2:
                return cur.fixed<uint16_t>();
        case DW_FORM::data4:
                return cur.fixed<uint32_t>();
        case DW_FORM::data8:
                return cur.fixed<uint64_t>();
        case DW_FORM::udata:
                return cur.uleb128();
        default:
                throw value_type_mismatch("cannot read " + to_string(typ) + " as uconstant");
        }
}

int64_t
value::as_sconstant() const
{
        cursor cur(cu->data(), offset);
        switch (form) {
        case DW_FORM::data1:
                return cur.fixed<int8_t>();
        case DW_FORM::data2:
                return cur.fixed<int16_t>();
        case DW_FORM::data4:
                return cur.fixed<int32_t>();
        case DW_FORM::data8:
                return cur.fixed<int64_t>();
        case DW_FORM::sdata:
                return cur.sleb128();
        case DW_FORM::implicit_const:
                return m_implicit_val;
        default:
                throw value_type_mismatch("cannot read " + to_string(typ) + " as sconstant");
        }
}

expr
value::as_exprloc() const
{
        cursor cur(cu->data(), offset);
        size_t size;
        // Prior to DWARF 4, exprlocs were encoded as blocks.
        switch (form) {
        case DW_FORM::exprloc:
        case DW_FORM::block:
                size = cur.uleb128();
                break;
        case DW_FORM::block1:
                size = cur.fixed<uint8_t>();
                break;
        case DW_FORM::block2:
                size = cur.fixed<uint16_t>();
                break;
        case DW_FORM::block4:
                size = cur.fixed<uint32_t>();
                break;
        default:
                throw value_type_mismatch("cannot read " + to_string(typ) + " as exprloc");
        }
        return expr(cu, cur.get_section_offset(), size);
}

bool
value::as_flag() const
{
        switch (form) {
        case DW_FORM::flag: {
                cursor cur(cu->data(), offset);
                return cur.fixed<ubyte>() != 0;
        }
        case DW_FORM::flag_present:
                return true;
        default:
                throw value_type_mismatch("cannot read " + to_string(typ) + " as flag");
        }
}

rangelist
value::as_rangelist() const
{
        section_offset off = as_sec_offset();

        // The compilation unit may not have a base address.  In this
        // case, the first entry in the range list must be a base
        // address entry, but we'll just assume 0 for the initial base
        // address.
        die cudie = cu->root();
        taddr cu_low_pc = cudie.has(DW_AT::low_pc) ? at_low_pc(cudie) : 0;
        const bool dwarf5 = cu->get_version() >= 5;
        auto sec = dwarf5
                ? range_list_table(cu, off)
                : cu->get_dwarf().get_section(section_type::ranges);
        shared_ptr<section> addr_sec;
        section_offset addr_base = 0;
        if (dwarf5 && cudie.has(DW_AT::addr_base)) {
                addr_base = cudie[DW_AT::addr_base].as_sec_offset();
                addr_sec = address_table(cu, addr_base);
        }
        auto cusec = cu->data();
        return rangelist(
                sec, off, dwarf5 ? sec->addr_size : cusec->addr_size,
                cu_low_pc, addr_sec, addr_base);
}

die
value::as_reference() const
{
        section_offset off;
        // XXX Would be nice if we could avoid this.  The cursor is
        // all overhead here.
        cursor cur(cu->data(), offset);
        switch (form) {
        case DW_FORM::ref1:
                off = cur.fixed<ubyte>();
                break;
        case DW_FORM::ref2:
                off = cur.fixed<uhalf>();
                break;
        case DW_FORM::ref4:
                off = cur.fixed<uword>();
                break;
        case DW_FORM::ref8:
                off = cur.fixed<uint64_t>();
                break;
        case DW_FORM::ref_udata:
                off = cur.uleb128();
                break;

        case DW_FORM::ref_addr: {
                off = cur.offset();
                // These seem to be extremely rare in practice (I
                // haven't been able to get gcc to produce a
                // ref_addr), so it's not worth caching this lookup.
                const compilation_unit *base_cu = nullptr;
                for (auto &file_cu : cu->get_dwarf().compilation_units()) {
                        if (file_cu.get_section_offset() > off)
                                break;
                        base_cu = &file_cu;
                }
                die d(base_cu);
                d.read(off - base_cu->get_section_offset());
                return d;
        }

        case DW_FORM::ref_sig8: {
                uint64_t sig = cur.fixed<uint64_t>();
                try {
                        return cu->get_dwarf().get_type_unit(sig).type();
                } catch (std::out_of_range &e) {
                        throw format_error("unknown type signature 0x" + to_hex(sig));
                }
        }

        default:
                throw value_type_mismatch("cannot read " + to_string(typ) + " as reference");
        }

        die d(cu);
        d.read(off);
        return d;
}

void
value::as_string(string &buf) const
{
        size_t size;
        const char *p = as_cstr(&size);
        buf.resize(size);
        memmove(&buf.front(), p, size);
}

string
value::as_string() const
{
        size_t size;
        const char *s = as_cstr(&size);
        return string(s, size);
}

const char *
value::as_cstr(size_t *size_out) const
{
        cursor cur(cu->data(), offset);
        switch (form) {
        case DW_FORM::string:
                return cur.cstr(size_out);
        case DW_FORM::strp: {
                section_offset off = cur.offset();
                cursor scur(cu->get_dwarf().get_section(section_type::str), off);
                return scur.cstr(size_out);
        }
        case DW_FORM::line_strp: {
                section_offset off = cur.offset();
                cursor scur(cu->get_dwarf().get_section(section_type::line_str), off);
                return scur.cstr(size_out);
        }
        case DW_FORM::strp_sup:
                // DWARF5 supplementary object files / split DWARF.
                // We don't currently support resolving supplementary strings,
                // so treat this form as "string unavailable" rather than throwing.
                if (size_out)
                        *size_out = 0;
                return "";
        case DW_FORM::strx:
        case DW_FORM::strx1:
        case DW_FORM::strx2:
        case DW_FORM::strx3:
        case DW_FORM::strx4: {
                uint64_t index;
                if (form == DW_FORM::strx) index = cur.uleb128();
                else if (form == DW_FORM::strx1) index = cur.fixed<uint8_t>();
                else if (form == DW_FORM::strx2) index = cur.fixed<uint16_t>();
                else if (form == DW_FORM::strx3) {
                        uint32_t v = cur.fixed<uint8_t>();
                        v |= cur.fixed<uint8_t>() << 8;
                        v |= cur.fixed<uint8_t>() << 16;
                        index = v;
                }
                else index = cur.fixed<uint32_t>();

                die d = cu->root();
                if (!d.has(DW_AT::str_offsets_base))
                        throw format_error("DW_FORM_strx used without DW_AT_str_offsets_base");
                section_offset base = d[DW_AT::str_offsets_base].as_sec_offset();

                auto str_offsets = cu->get_dwarf().get_section(section_type::str_offsets);
                unsigned offset_size = (cu->data()->fmt == format::dwarf64) ? 8 : 4;
                cursor scur(str_offsets, base + index * offset_size);
                
                section_offset str_off;
                if (offset_size == 4) str_off = scur.fixed<uint32_t>();
                else str_off = scur.fixed<uint64_t>();
                
                cursor str_cur(cu->get_dwarf().get_section(section_type::str), str_off);
                return str_cur.cstr(size_out);
        }
        default:
                throw value_type_mismatch("cannot read " + to_string(typ) + " as string");
        }
}

section_offset
value::as_sec_offset() const
{
        // Prior to DWARF 4, sec_offsets were encoded as data4 or
        // data8.
        cursor cur(cu->data(), offset);
        switch (form) {
        case DW_FORM::data4:
                return cur.fixed<uint32_t>();
        case DW_FORM::data8:
                return cur.fixed<uint64_t>();
        case DW_FORM::sec_offset:
                return cur.offset();
        case DW_FORM::loclistx: {
                uint64_t index = cur.uleb128();
                die d = cu->root();
                if (!d.has(DW_AT::loclists_base))
                        throw format_error("DW_FORM_loclistx used without DW_AT_loclists_base");
                section_offset base = d[DW_AT::loclists_base].as_sec_offset();
                return indexed_list_offset(
                        cu, section_type::loclists, base, index);
        }
        case DW_FORM::rnglistx: {
                uint64_t index = cur.uleb128();
                die d = cu->root();
                if (!d.has(DW_AT::rnglists_base))
                        throw format_error("DW_FORM_rnglistx used without DW_AT_rnglists_base");
                section_offset base = d[DW_AT::rnglists_base].as_sec_offset();
                return indexed_list_offset(
                        cu, section_type::rnglists, base, index);
        }
        default:
                throw value_type_mismatch("cannot read " + to_string(typ) + " as sec_offset");
        }
}

void
value::resolve_indirect(DW_AT name)
{
        if (form != DW_FORM::indirect)
                return;

        cursor c(cu->data(), offset);
        DW_FORM form;
        do {
                form = (DW_FORM)c.uleb128();
        } while (form == DW_FORM::indirect);
        typ = attribute_spec(name, form).type;
        offset = c.get_section_offset();
}

string
to_string(const value &v)
{
        switch (v.get_type()) {
        case value::type::invalid:
                return "<invalid value type>";
        case value::type::address:
                return "0x" + to_hex(v.as_address());
        case value::type::block: {
                size_t size;
                const char *b = (const char*)v.as_block(&size);
                string res = ::to_string(size) + " byte block:";
                for (size_t pos = 0; pos < size; ++pos) {
                        res += ' ';
                        res += to_hex(b[pos]);
                }
                return res;
        }
        case value::type::constant:
                return "0x" + to_hex(v.as_uconstant());
        case value::type::uconstant:
                return ::to_string(v.as_uconstant());
        case value::type::sconstant:
                return ::to_string(v.as_sconstant());
        case value::type::exprloc:
                // XXX
                return "<exprloc>";
        case value::type::flag:
                return v.as_flag() ? "true" : "false";
        case value::type::line:
                return "<line 0x" + to_hex(v.as_sec_offset()) + ">";
        case value::type::loclist:
                return "<loclist 0x" + to_hex(v.as_sec_offset()) + ">";
        case value::type::mac:
                return "<mac 0x" + to_hex(v.as_sec_offset()) + ">";
        case value::type::rangelist:
                return "<rangelist 0x" + to_hex(v.as_sec_offset()) + ">";
        case value::type::reference: {
                die d = v.as_reference();
                auto tu = dynamic_cast<const type_unit*>(&d.get_unit());
                if (tu)
                        return "<.debug_types+0x" + to_hex(d.get_section_offset()) + ">";
                return "<0x" + to_hex(d.get_section_offset()) + ">";
        }
        case value::type::string:
                return v.as_string();
        case value::type::sec_offset:
                return "<sec_offset 0x" + to_hex(v.as_sec_offset()) + ">";
        }
        return "<unexpected value type " + to_string(v.get_type()) + ">";
}

DWARFPP_END_NAMESPACE

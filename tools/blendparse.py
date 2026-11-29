# blendparse.py - author: Tomas Vyletal (vyl0034)
# Parts of this file were generated or edited with AI assistance (Claude, Anthropic).
"""Minimal .blend reader (Blender 5.x, large header format) - enough to inspect meshes."""
import struct, sys, compression.zstd as zstd


class Blend:
    def __init__(self, path):
        d = open(path, 'rb').read()
        if d[:4] == b'\x28\xb5\x2f\xfd':
            d = zstd.decompress(d)
        self.d = d
        assert d[:7] == b'BLENDER'
        if d[7:9] == b'17':   # new header: BLENDER17-01v0502
            self.hsize = 17
            self.large = True
        else:
            self.hsize = 12
            self.large = False
        self.blocks = []
        self.addr = {}
        p = self.hsize
        while p < len(d):
            if self.large:
                code, sdna, old, ln, nr = struct.unpack_from('<4sIQqq', d, p)
                p += 32
            else:
                code, ln, old, sdna, nr = struct.unpack_from('<4siQii', d, p)
                p += 24
            code = code.rstrip(b'\0').decode('latin1')
            blk = dict(code=code, sdna=sdna, old=old, len=ln, nr=nr, off=p)
            self.blocks.append(blk)
            if old:
                self.addr[old] = blk
            p += ln
            if code == 'ENDB':
                break
        self.parse_sdna(next(b for b in self.blocks if b['code'] == 'DNA1'))

    def parse_sdna(self, b):
        d = self.d
        p = b['off']
        base = p
        assert d[p:p + 4] == b'SDNA'
        p += 4

        def strs(p, tag):
            assert d[p:p + 4] == tag, (d[p:p + 4], tag)
            p += 4
            n, = struct.unpack_from('<i', d, p)
            p += 4
            out = []
            for _ in range(n):
                e = d.index(b'\0', p)
                out.append(d[p:e].decode('latin1'))
                p = e + 1
            p = base + ((p - base + 3) & ~3)
            return out, p

        self.names, p = strs(p, b'NAME')
        self.types, p = strs(p, b'TYPE')
        assert d[p:p + 4] == b'TLEN'
        p += 4
        self.tlen = list(struct.unpack_from('<%dh' % len(self.types), d, p))
        p += 2 * len(self.types)
        p = base + ((p - base + 3) & ~3)
        assert d[p:p + 4] == b'STRC'
        p += 4
        n, = struct.unpack_from('<i', d, p)
        p += 4
        self.structs = []
        self.struct_by_type = {}
        for i in range(n):
            t, nf = struct.unpack_from('<hh', d, p)
            p += 4
            fields = []
            for _ in range(nf):
                ft, fn = struct.unpack_from('<hh', d, p)
                p += 4
                fields.append((self.types[ft], self.names[fn]))
            self.structs.append((self.types[t], fields))
            self.struct_by_type[self.types[t]] = i
        # field offsets
        self.layout = {}
        for tname, fields in self.structs:
            off = 0
            lay = {}
            for ft, fn in fields:
                size = self.field_size(ft, fn)
                base = fn.lstrip('*').split('[')[0]
                if fn.startswith('(*'):
                    base = fn[2:fn.index(')')]
                lay[base] = (off, ft, fn, size)
                off += size
            self.layout[tname] = lay

    def field_size(self, ft, fn):
        if fn.startswith('*') or fn.startswith('(*'):
            s = 8
        else:
            s = self.tlen[self.types.index(ft)]
        mult = 1
        rest = fn
        while '[' in rest:
            a = rest.index('[')
            b = rest.index(']')
            mult *= int(rest[a + 1:b])
            rest = rest[b + 1:]
        return s * mult

    def stype(self, blk):
        return self.structs[blk['sdna']][0]

    def get(self, tname, base_off, field):
        off, ft, fn, size = self.layout[tname][field]
        p = base_off + off
        d = self.d
        if fn.startswith('*') or fn.startswith('(*'):
            return struct.unpack_from('<Q', d, p)[0]
        fmt = {'int': 'i', 'float': 'f', 'short': 'h', 'char': 'b', 'uchar': 'B', 'int64_t': 'q',
               'uint64_t': 'Q', 'double': 'd', 'int8_t': 'b', 'uint8_t': 'B', 'int16_t': 'h',
               'uint16_t': 'H', 'int32_t': 'i', 'uint32_t': 'I', 'bool': 'B'}.get(ft)
        if '[' in fn:
            if ft == 'char':
                raw = d[p:p + size]
                return raw.split(b'\0')[0].decode('latin1', 'replace')
            if fmt:
                cnt = size // struct.calcsize(fmt)
                return list(struct.unpack_from('<%d%s' % (cnt, fmt), d, p))
            return p
        if fmt:
            return struct.unpack_from('<' + fmt, d, p)[0]
        return p  # embedded struct offset


if __name__ == '__main__':
    b = Blend(sys.argv[1])
    from collections import Counter
    print(Counter((x['code'], b.stype(x)) for x in b.blocks if x['code'] not in ('DATA',)))
    for t in sys.argv[2:]:
        print(t, [(k, v[1], v[2]) for k, v in b.layout[t].items()])

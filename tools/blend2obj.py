# blend2obj.py - author: Tomas Vyletal (vyl0034)
# Parts of this file were generated or edited with AI assistance (Claude, Anthropic).
"""Convert meshes from a Blender 5.x .blend file into a Wavefront OBJ (positions, normals, uv).
Usage: python blend2obj.py input.blend output.obj [object-name-filter ...]
Object transforms (loc / euler rot XYZ / scale, parent chain) are applied; Blender Z-up is converted to OpenGL Y-up."""
import sys, os, math, struct
sys.path.insert(0, os.path.dirname(__file__))
from blendparse import Blend

b = Blend(sys.argv[1])
blocks = b.blocks
index_of = {id(x): i for i, x in enumerate(blocks)}


def resolve(ptr, after_blk):
    """Blender 5 may reuse addresses: find the first block with this address after the owner block."""
    if not ptr:
        return None
    start = index_of[id(after_blk)]
    for j in range(start + 1, len(blocks)):
        if blocks[j]['old'] == ptr:
            return blocks[j]
        if blocks[j]['code'] not in ('DATA',) and j > start + 1 and blocks[j]['code'] != 'ENDB':
            pass
    return b.addr.get(ptr)


def cstr(blk):
    raw = b.d[blk['off']:blk['off'] + blk['len']]
    return raw.split(b'\0')[0].decode('latin1')


def read_mesh(me):
    o = me['off']
    nv = b.get('Mesh', o, 'totvert')
    npoly = b.get('Mesh', o, 'totpoly')
    nl = b.get('Mesh', o, 'totloop')
    offs_blk = resolve(b.get('Mesh', o, 'poly_offset_indices'), me)
    offs = struct.unpack_from('<%di' % (npoly + 1), b.d, offs_blk['off'])
    ast = b.get('Mesh', o, 'attribute_storage')
    an = b.get('AttributeStorage', ast, 'dna_attributes_num')
    ablk = resolve(b.get('AttributeStorage', ast, 'dna_attributes'), me)
    asz = b.tlen[b.types.index('Attribute')]
    attrs = {}
    for i in range(an):
        ao = ablk['off'] + i * asz
        name = cstr(resolve(b.get('Attribute', ao, 'name'), me))
        dtype = b.get('Attribute', ao, 'data_type')
        dom = b.get('Attribute', ao, 'domain')
        st = b.get('Attribute', ao, 'storage_type')
        dblk = resolve(b.get('Attribute', ao, 'data'), me)
        arr = None
        if st == 0 and dblk:
            dp = b.get('AttributeArray', dblk['off'], 'data')
            size = b.get('AttributeArray', dblk['off'], 'size')
            arr = (resolve(dp, me), size)
        attrs[name] = (dtype, dom, st, arr)
    return nv, npoly, nl, offs, attrs


def arr_floats(arr, comps):
    blk, size = arr
    return [struct.unpack_from('<%df' % comps, b.d, blk['off'] + i * 4 * comps) for i in range(size)]


def arr_ints(arr):
    blk, size = arr
    return struct.unpack_from('<%di' % size, b.d, blk['off'])


def euler_xyz(rx, ry, rz):
    cx, sx, cy, sy, cz, sz = math.cos(rx), math.sin(rx), math.cos(ry), math.sin(ry), math.cos(rz), math.sin(rz)
    X = [[1, 0, 0], [0, cx, -sx], [0, sx, cx]]
    Y = [[cy, 0, sy], [0, 1, 0], [-sy, 0, cy]]
    Z = [[cz, -sz, 0], [sz, cz, 0], [0, 0, 1]]
    return mm3(Z, mm3(Y, X))


def mm3(A, B):
    return [[sum(A[i][k] * B[k][j] for k in range(3)) for j in range(3)] for i in range(3)]


def mm4(A, B):
    return [[sum(A[i][k] * B[k][j] for k in range(4)) for j in range(4)] for i in range(4)]


def local_matrix(o):
    loc = b.get('Object', o, 'loc')
    rot = b.get('Object', o, 'rot')
    size = b.get('Object', o, 'size')
    R = euler_xyz(*rot)
    M = [[R[i][j] * size[j] for j in range(3)] + [loc[i]] for i in range(3)]
    M.append([0, 0, 0, 1])
    return M


def obj_by_addr():
    out = {}
    for blk in blocks:
        if blk['code'] == 'OB':
            out[blk['old']] = blk
    return out


obs = obj_by_addr()


def world_matrix(blk):
    o = blk['off']
    M = local_matrix(o)
    par = b.get('Object', o, 'parent')
    if par and par in obs:
        pinv = b.get('Object', o, 'parentinv')  # float[16] column-major
        PI = [[pinv[c * 4 + r] for c in range(4)] for r in range(4)]
        M = mm4(world_matrix(obs[par]), mm4(PI, M))
    return M


def xf(M, p, w=1.0):
    return [M[i][0] * p[0] + M[i][1] * p[1] + M[i][2] * p[2] + M[i][3] * w for i in range(3)]


def zup_to_yup(v):
    return (v[0], v[2], -v[1])


def normalize(v):
    l = math.sqrt(sum(c * c for c in v)) or 1.0
    return [c / l for c in v]


def cross(a, b_):
    return [a[1] * b_[2] - a[2] * b_[1], a[2] * b_[0] - a[0] * b_[2], a[0] * b_[1] - a[1] * b_[0]]


def sub(a, b_):
    return [a[i] - b_[i] for i in range(3)]


filters = sys.argv[3:]
meshes = {blk['old']: blk for blk in blocks if blk['code'] == 'ME'}
out = ['# converted from %s by blend2obj.py (Z-up -> Y-up)' % os.path.basename(sys.argv[1])]
vbase = tbase = nbase = 1
lo = [1e9] * 3
hi = [-1e9] * 3
for ob in blocks:
    if ob['code'] != 'OB' or b.get('Object', ob['off'], 'type') != 1:
        continue
    name = b.get('ID', b.get('Object', ob['off'], 'id'), 'name')[2:]
    if filters and not any(f in name for f in filters):
        continue
    me = meshes.get(b.get('Object', ob['off'], 'data'))
    if not me:
        continue
    nv, npoly, nl, offs, attrs = read_mesh(me)
    if os.environ.get('BDEBUG'):
        for k, v in attrs.items(): print('   ', k, v[0], v[1], v[2], (v[3][0]['len'], v[3][1]) if v[3] and v[3][0] else v[3])
    pos = arr_floats(attrs['position'][3], 3)
    corner_vert = arr_ints(attrs['.corner_vert'][3])
    uvname = next((k for k, v in attrs.items() if v[1] == 3 and v[0] == 49 and not k.startswith('.')), None)
    if uvname is None:  # fallback: any float2 corner attribute
        uvname = next((k for k, v in attrs.items() if v[1] == 3 and not k.startswith('.') and v[3] and v[3][0]['len'] == 8 * nl), None)
    uv = arr_floats(attrs[uvname][3], 2) if uvname else [(0.0, 0.0)] * nl
    sharp = None
    if 'sharp_face' in attrs and attrs['sharp_face'][3]:
        blk, size = attrs['sharp_face'][3]
        sharp = b.d[blk['off']:blk['off'] + size]
    M = world_matrix(ob)
    wpos = [zup_to_yup(xf(M, p)) for p in pos]
    # smooth vertex normals (area weighted), flat for sharp faces
    vn = [[0.0, 0.0, 0.0] for _ in range(nv)]
    fnorm = []
    for f in range(npoly):
        idx = [corner_vert[c] for c in range(offs[f], offs[f + 1])]
        n = [0.0, 0.0, 0.0]
        for k in range(1, len(idx) - 1):
            c = cross(sub(wpos[idx[k]], wpos[idx[0]]), sub(wpos[idx[k + 1]], wpos[idx[0]]))
            n = [n[i] + c[i] for i in range(3)]
        fnorm.append(n)
        for v in idx:
            vn[v] = [vn[v][i] + n[i] for i in range(3)]
    out.append('o %s' % name)
    for p in wpos:
        out.append('v %.6f %.6f %.6f' % tuple(p))
        lo = [min(lo[i], p[i]) for i in range(3)]
        hi = [max(hi[i], p[i]) for i in range(3)]
    for t in uv:
        out.append('vt %.6f %.6f' % t)
    for n in vn:
        out.append('vn %.6f %.6f %.6f' % tuple(normalize(n)))
    fn_base = nbase + nv
    flat_count = 0
    for f in range(npoly):
        if sharp and sharp[f]:
            out.append('vn %.6f %.6f %.6f' % tuple(normalize(fnorm[f])))
            flat_count += 1
    flat_idx = fn_base
    for f in range(npoly):
        corners = range(offs[f], offs[f + 1])
        if sharp and sharp[f]:
            out.append('f ' + ' '.join('%d/%d/%d' % (vbase + corner_vert[c], tbase + c, flat_idx) for c in corners))
            flat_idx += 1
        else:
            out.append('f ' + ' '.join('%d/%d/%d' % (vbase + corner_vert[c], tbase + c, nbase + corner_vert[c]) for c in corners))
    vbase += nv
    tbase += nl
    nbase += nv + flat_count
    print('%-20s verts %6d faces %6d uv=%s sharp=%s' % (name, nv, npoly, uvname, sharp is not None))
open(sys.argv[2], 'w').write('\n'.join(out) + '\n')
print('bbox', [round(x, 3) for x in lo], [round(x, 3) for x in hi])

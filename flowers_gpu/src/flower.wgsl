struct Cell {
    filled: u32,
    color: vec3<f32>,
    _pad: f32,
};

struct Cells {
    data: array<Cell>,
};

@group(0) @binding(0)
var<storage, read> cells_in: Cells;

@group(0) @binding(1)
var<storage, read_write> cells_out: Cells;

@group(0) @binding(2)
var<uniform> uniforms: vec4<u32>; // width, height, frame, unused

const dirs: array<vec2<i32>, 8> = array(
    vec2(-1,0), vec2(1,0), vec2(0,-1), vec2(0,1),
    vec2(-1,-1), vec2(-1,1), vec2(1,-1), vec2(1,1)
);

fn hash(x: u32) -> u32 {
    var v = x;
    v ^= v >> 16;
    v *= 0x7feb352d;
    v ^= v >> 15;
    v *= 0x846ca68b;
    v ^= v >> 16;
    return v;
}

fn rand(seed: u32) -> f32 {
    return f32(hash(seed)) / 4294967295.0;
}

@compute @workgroup_size(16,16)
fn main_cs(@builtin(global_invocation_id) gid: vec3<u32>) {
    let x = i32(gid.x);
    let y = i32(gid.y);
    let w = i32(uniforms.x);
    let h = i32(uniforms.y);

    if (x >= w || y >= h) { return; }

    let i = y * w + x;
    let cell = cells_in.data[i];

    // Copy by default
    cells_out.data[i] = cell;

    if (cell.filled == 0u) { return; }

    let r = hash(u32(i) ^ uniforms.z);
    let dir = i32(r & 7u);
    let np = vec2(x, y) + dirs[dir];

    if (np.x < 0 || np.y < 0 || np.x >= w || np.y >= h) { return; }

    let ni = np.y * w + np.x;

    if (cells_in.data[ni].filled != 0u) { return; }

    let mut_color =
        cell.color +
        (rand(u32(i) + uniforms.z) * 2.0 - 1.0) * 0.02;

    cells_out.data[ni].filled = 1u;
    cells_out.data[ni].color = clamp(mut_color, vec3(0.0), vec3(1.0));
}

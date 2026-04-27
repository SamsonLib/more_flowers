use bytemuck::{Pod, Zeroable};
use image::{ImageBuffer, Rgba};
use std::sync::mpsc;
use wgpu::{util::DeviceExt, ShaderSource};

fn write_png(path: &str, width: u32, height: u32, cells: &[Cell]) {
    let mut img: ImageBuffer<Rgba<u8>, Vec<u8>> = ImageBuffer::new(width, height);

    for y in 0..height {
        for x in 0..width {
            let idx = (y * width + x) as usize;
            let cell = &cells[idx];

            let pixel = if cell.filled != 0 {
                Rgba([
                    (cell.color[0].clamp(0.0, 1.0) * 255.0) as u8,
                    (cell.color[1].clamp(0.0, 1.0) * 255.0) as u8,
                    (cell.color[2].clamp(0.0, 1.0) * 255.0) as u8,
                    255,
                ])
            } else {
                Rgba([0, 0, 0, 255])
            };

            img.put_pixel(x, y, pixel);
        }
    }

    img.save(path).unwrap();
}

#[repr(C)]
#[derive(Copy, Clone, Pod, Zeroable, Debug)]
struct Cell {
    filled: u32,
    color: [f32; 3],
    _pad: f32,
}

#[repr(C)]
#[derive(Copy, Clone, Pod, Zeroable, Debug)]
struct Uniforms {
    width: u32,
    height: u32,
    frame: u32,
    _pad: u32,
}

#[tokio::main]
async fn main() {
    env_logger::init();

    let width = 1920;
    let height = 1080;
    let cell_count = (width * height) as usize;
    let cell_size = std::mem::size_of::<Cell>();
    let total_buffer_size = (cell_count * cell_size) as u64;

    println!("=== GPU Flower Simulation ===");
    println!("Grid: {}x{} ({} cells)", width, height, cell_count);

    // --- WGPU Setup ---
    let instance = wgpu::Instance::new(&wgpu::InstanceDescriptor {
        backends: wgpu::Backends::all(),
        ..Default::default()
    });

    let adapter = instance
        .request_adapter(&wgpu::RequestAdapterOptions {
            power_preference: wgpu::PowerPreference::HighPerformance,
            force_fallback_adapter: false,
            compatible_surface: None,
        })
        .await
        .expect("Failed to find adapter");

    let (device, queue) = adapter
        .request_device(&Default::default())
        .await
        .expect("Failed to create device");

    // --- Buffers ---
    let mut initial_cells = vec![
        Cell {
            filled: 0,
            color: [0.0, 0.0, 0.0],
            _pad: 0.0
        };
        cell_count
    ];

    // Seed at position (500, 500) like C++ version
    let seed_idx = (500 * width + 500) as usize;
    initial_cells[seed_idx].filled = 1;
    initial_cells[seed_idx].color = [1.0, 1.0, 0.0]; // Green

    let cells_a = device.create_buffer_init(&wgpu::util::BufferInitDescriptor {
        label: Some("Cells A"),
        contents: bytemuck::cast_slice(&initial_cells),
        usage: wgpu::BufferUsages::STORAGE
            | wgpu::BufferUsages::COPY_SRC
            | wgpu::BufferUsages::COPY_DST,
    });

    let cells_b = device.create_buffer(&wgpu::BufferDescriptor {
        label: Some("Cells B"),
        size: total_buffer_size,
        usage: wgpu::BufferUsages::STORAGE
            | wgpu::BufferUsages::COPY_SRC
            | wgpu::BufferUsages::COPY_DST,
        mapped_at_creation: false,
    });

    let uniform_buffer = device.create_buffer(&wgpu::BufferDescriptor {
        label: Some("Uniform Buffer"),
        size: std::mem::size_of::<Uniforms>() as u64,
        usage: wgpu::BufferUsages::UNIFORM | wgpu::BufferUsages::COPY_DST,
        mapped_at_creation: false,
    });

    // Create atomic buffer for synchronization
    let atomic_buffer = device.create_buffer(&wgpu::BufferDescriptor {
        label: Some("Atomic Buffer"),
        size: (cell_count * std::mem::size_of::<u32>()) as u64,
        usage: wgpu::BufferUsages::STORAGE | wgpu::BufferUsages::COPY_DST,
        mapped_at_creation: false,
    });

    // --- Shader ---
    let shader = device.create_shader_module(wgpu::ShaderModuleDescriptor {
        label: Some("Flower Shader"),
        source: ShaderSource::Wgsl(std::borrow::Cow::Borrowed(
            r#"
            struct Cell {
                filled: u32,
                color: vec3<f32>,
                _pad: f32,
            };

            struct Cells {
                data: array<Cell>,
            };

            struct AtomicBuffer {
                data: array<atomic<u32>>,
            };

            @group(0) @binding(0)
            var<storage, read> cells_in: Cells;

            @group(0) @binding(1)
            var<storage, read_write> cells_out: Cells;

            @group(0) @binding(2)
            var<uniform> uniforms: vec4<u32>; // width, height, frame, unused

            @group(0) @binding(3)
            var<storage, read_write> atomic_flags: AtomicBuffer;

            const dirs: array<vec2<i32>, 8> = array(
                vec2(-1, 0), vec2(1, 0), vec2(0, -1), vec2(0, 1),
                vec2(-1, -1), vec2(-1, 1), vec2(1, -1), vec2(1, 1)
            );

            fn hash(x: u32) -> u32 {
                var v = x;
                v ^= v >> 16u;
                v *= 0x7feb352du;
                v ^= v >> 15u;
                v *= 0x846ca68bu;
                v ^= v >> 16u;
                return v;
            }

            fn rand(seed: u32) -> f32 {
                return f32(hash(seed)) / 4294967295.0;
            }

            @compute @workgroup_size(16, 16)
            fn main_cs(@builtin(global_invocation_id) gid: vec3<u32>) {
                let w = i32(uniforms.x);
                let h = i32(uniforms.y);
                let x = i32(gid.x);
                let y = i32(gid.y);

                if (x >= w || y >= h) {
                    return;
                }

                let i = y * w + x;

                // Always start by copying input to output (like a full grid step)
                cells_out.data[i] = cells_in.data[i];

                let cell = cells_in.data[i];

                // Only filled cells attempt to spread
                if (cell.filled == 0u) {
                    return;
                }

                // Random direction per filled cell per step
                let r = hash(u32(i) ^ uniforms.z * 1664525u);
                let dir = i32(r & 7u);
                let np = vec2(x, y) + dirs[dir];

                // Bounds check
                if (np.x < 0 || np.y < 0 || np.x >= w || np.y >= h) {
                    return;
                }

                let ni = np.y * w + np.x;

                // Check target occupancy from INPUT buffer
                if (cells_in.data[ni].filled != 0u) {
                    return;
                }

                // Mutate color (matches CPU logic)
                let seed = uniforms.z * 10007u + u32(i);
                let mc = vec3(
                    clamp(cell.color.x + (rand(seed + 1u) * 2.0 - 1.0) * 0.02, 0.0, 1.0),
                    clamp(cell.color.y + (rand(seed + 2u) * 2.0 - 1.0) * 0.02, 0.0, 1.0),
                    clamp(cell.color.z + (rand(seed + 3u) * 2.0 - 1.0) * 0.02, 0.0, 1.0)
                );

                // Atomic claim, equivalent to "if (!isFilled[nidx]) plant(...)"
                let prev = atomicCompareExchangeWeak(
                    &atomic_flags.data[ni],
                    0u,
                    1u
                );

                if (prev.exchanged) {
                    cells_out.data[ni].filled = 1u;
                    cells_out.data[ni].color = mc;
                }
            }

        "#,
        )),
    });

    // --- Pipeline ---
    let bind_group_layout = device.create_bind_group_layout(&wgpu::BindGroupLayoutDescriptor {
        label: Some("Bind Group Layout"),
        entries: &[
            wgpu::BindGroupLayoutEntry {
                binding: 0,
                visibility: wgpu::ShaderStages::COMPUTE,
                ty: wgpu::BindingType::Buffer {
                    ty: wgpu::BufferBindingType::Storage { read_only: true },
                    has_dynamic_offset: false,
                    min_binding_size: None,
                },
                count: None,
            },
            wgpu::BindGroupLayoutEntry {
                binding: 1,
                visibility: wgpu::ShaderStages::COMPUTE,
                ty: wgpu::BindingType::Buffer {
                    ty: wgpu::BufferBindingType::Storage { read_only: false },
                    has_dynamic_offset: false,
                    min_binding_size: None,
                },
                count: None,
            },
            wgpu::BindGroupLayoutEntry {
                binding: 2,
                visibility: wgpu::ShaderStages::COMPUTE,
                ty: wgpu::BindingType::Buffer {
                    ty: wgpu::BufferBindingType::Uniform,
                    has_dynamic_offset: false,
                    min_binding_size: None,
                },
                count: None,
            },
            wgpu::BindGroupLayoutEntry {
                binding: 3,
                visibility: wgpu::ShaderStages::COMPUTE,
                ty: wgpu::BindingType::Buffer {
                    ty: wgpu::BufferBindingType::Storage { read_only: false },
                    has_dynamic_offset: false,
                    min_binding_size: None,
                },
                count: None,
            },
        ],
    });

    let pipeline_layout = device.create_pipeline_layout(&wgpu::PipelineLayoutDescriptor {
        label: Some("Pipeline Layout"),
        bind_group_layouts: &[&bind_group_layout],
        immediate_size: 0,
    });

    let compute_pipeline = device.create_compute_pipeline(&wgpu::ComputePipelineDescriptor {
        label: Some("Compute Pipeline"),
        layout: Some(&pipeline_layout),
        module: &shader,
        entry_point: Some("main_cs"),
        compilation_options: Default::default(),
        cache: None,
    });

    // --- Bind Groups ---
    let bind_group_ab = device.create_bind_group(&wgpu::BindGroupDescriptor {
        label: Some("Bind Group A -> B"),
        layout: &bind_group_layout,
        entries: &[
            wgpu::BindGroupEntry {
                binding: 0,
                resource: cells_a.as_entire_binding(),
            },
            wgpu::BindGroupEntry {
                binding: 1,
                resource: cells_b.as_entire_binding(),
            },
            wgpu::BindGroupEntry {
                binding: 2,
                resource: uniform_buffer.as_entire_binding(),
            },
            wgpu::BindGroupEntry {
                binding: 3,
                resource: atomic_buffer.as_entire_binding(),
            },
        ],
    });

    let bind_group_ba = device.create_bind_group(&wgpu::BindGroupDescriptor {
        label: Some("Bind Group B -> A"),
        layout: &bind_group_layout,
        entries: &[
            wgpu::BindGroupEntry {
                binding: 0,
                resource: cells_b.as_entire_binding(),
            },
            wgpu::BindGroupEntry {
                binding: 1,
                resource: cells_a.as_entire_binding(),
            },
            wgpu::BindGroupEntry {
                binding: 2,
                resource: uniform_buffer.as_entire_binding(),
            },
            wgpu::BindGroupEntry {
                binding: 3,
                resource: atomic_buffer.as_entire_binding(),
            },
        ],
    });

    // --- Run Simulation ---
    println!("Running simulation...");

    let iterations = 500; // Run for 500 frames
    let workgroups_x = (width + 15) / 16;
    let workgroups_y = (height + 15) / 16;

    for i in 0..iterations {
        let uniforms = Uniforms {
            width,
            height,
            frame: i,
            _pad: 0,
        };
        queue.write_buffer(&uniform_buffer, 0, bytemuck::bytes_of(&uniforms));
        queue.write_buffer(&cells_a, 0, bytemuck::cast_slice(&initial_cells));
        queue.write_buffer(&cells_b, 0, bytemuck::cast_slice(&initial_cells));

        let mut encoder = device.create_command_encoder(&wgpu::CommandEncoderDescriptor {
            label: Some(&format!("Encoder {}", i)),
        });

        // Clear atomic buffer before each iteration
        encoder.clear_buffer(&atomic_buffer, 0, None);

        {
            let mut pass = encoder.begin_compute_pass(&wgpu::ComputePassDescriptor {
                label: Some("Compute Pass"),
                timestamp_writes: None,
            });

            pass.set_pipeline(&compute_pipeline);

            if i % 2 == 0 {
                pass.set_bind_group(0, &bind_group_ab, &[]);
            } else {
                pass.set_bind_group(0, &bind_group_ba, &[]);
            }

            pass.dispatch_workgroups(workgroups_x, workgroups_y, 1);
        }

        queue.submit(Some(encoder.finish()));

        if i % 100 == 0 {
            println!("  Frame {}/{}", i, iterations);
        }
    }

    // --- Readback ---
    println!("Reading back results...");

    let final_cells = if iterations % 2 == 0 {
        &cells_a
    } else {
        &cells_b
    };

    let temp_buffer = device.create_buffer(&wgpu::BufferDescriptor {
        label: Some("Readback Buffer"),
        size: total_buffer_size,
        usage: wgpu::BufferUsages::MAP_READ | wgpu::BufferUsages::COPY_DST,
        mapped_at_creation: false,
    });

    let mut encoder = device.create_command_encoder(&wgpu::CommandEncoderDescriptor {
        label: Some("Readback Encoder"),
    });
    encoder.copy_buffer_to_buffer(final_cells, 0, &temp_buffer, 0, total_buffer_size);
    queue.submit(Some(encoder.finish()));

    let (tx, rx) = mpsc::channel();
    temp_buffer
        .slice(..)
        .map_async(wgpu::MapMode::Read, move |result| {
            tx.send(result).unwrap();
        });

    let _ = device.poll(wgpu::PollType::Wait {
        submission_index: None,
        timeout: None,
    });
    rx.recv().unwrap().unwrap();

    let output_data = temp_buffer.slice(..).get_mapped_range();
    let output_cells: &[Cell] = bytemuck::cast_slice(&output_data);

    let filled_count = output_cells.iter().filter(|c| c.filled != 0).count();
    println!("\n=== Results ===");
    println!("Filled cells: {} / {}", filled_count, cell_count);

    write_png("output.png", width, height, output_cells);

    drop(output_data);
    temp_buffer.unmap();

    println!("\nDone! Saved to output.png");
}

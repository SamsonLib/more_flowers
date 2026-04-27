use window::{Color, Context, Key, Window};

fn main() {
    let mut window = Window::new(800, 600, "wgpu Window Example");

    let mut x = 400.0;
    let mut y = 300.0;

    window.run(move |ctx: &mut Context| {
        // Handle input
        let speed = 200.0 * ctx.delta_time;

        if ctx.is_key_down(Key::W) || ctx.is_key_down(Key::Up) {
            y -= speed;
        }
        if ctx.is_key_down(Key::S) || ctx.is_key_down(Key::Down) {
            y += speed;
        }
        if ctx.is_key_down(Key::A) || ctx.is_key_down(Key::Left) {
            x -= speed;
        }
        if ctx.is_key_down(Key::D) || ctx.is_key_down(Key::Right) {
            x += speed;
        }

        if ctx.is_key_down(Key::Escape) {
            ctx.exit();
        }

        // Rendering
        ctx.clear_background(Color::from_rgb(20, 20, 30));

        // Draw a moving circle
        ctx.draw_circle(x, y, 20.0, Color::RED);

        // Draw some rectangles
        ctx.draw_rect(50.0, 50.0, 100.0, 100.0, Color::GREEN);
        ctx.draw_rect(650.0, 450.0, 100.0, 100.0, Color::BLUE);

        // Draw border
        ctx.draw_rect(0.0, 0.0, 800.0, 5.0, Color::WHITE);
        ctx.draw_rect(0.0, 595.0, 800.0, 5.0, Color::WHITE);
        ctx.draw_rect(0.0, 0.0, 5.0, 600.0, Color::WHITE);
        ctx.draw_rect(795.0, 0.0, 5.0, 600.0, Color::WHITE);
    });
}

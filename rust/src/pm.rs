use simple_window::{Color, Event, Key, Window};

fn main() {
    let mut window = Window::new(800, 600, "Player Movement Demo");

    let mut player_x = 400.0;
    let mut player_y = 300.0;
    let speed = 200.0;

    window.run(|ctx| {
        // Handle events
        for event in &ctx.events {
            match event {
                Event::KeyDown(Key::Escape) => ctx.exit(),
                Event::Quit => ctx.exit(),
                _ => {}
            }
        }

        // Movement with WASD or arrow keys
        if ctx.is_key_down(Key::W) || ctx.is_key_down(Key::Up) {
            player_y -= speed * ctx.delta_time;
        }
        if ctx.is_key_down(Key::S) || ctx.is_key_down(Key::Down) {
            player_y += speed * ctx.delta_time;
        }
        if ctx.is_key_down(Key::A) || ctx.is_key_down(Key::Left) {
            player_x -= speed * ctx.delta_time;
        }
        if ctx.is_key_down(Key::D) || ctx.is_key_down(Key::Right) {
            player_x += speed * ctx.delta_time;
        }

        // Keep player on screen
        player_x = player_x.clamp(20.0, 780.0);
        player_y = player_y.clamp(20.0, 580.0);

        // Draw
        ctx.clear_background(Color::BLUE);
        ctx.draw_rect(player_x - 20.0, player_y - 20.0, 40.0, 40.0, Color::YELLOW);
    });
}

use simple_window::{Color, Event, Key, Window};

fn main() {
    let width = 1260;
    let height = 720;
    let mut window = Window::new(width, height, "");

    let mut x = 400.0;
    let mut y = 300.0;
    let mut vx = 200.0;
    let mut vy = 150.0;
    let radius = 20.0;

    window.run(|ctx| {
        let mut should_exit = false;
        for event in &ctx.events {
            match event {
                Event::KeyDown(Key::Escape) => should_exit = true,
                Event::Quit => should_exit = true,
                _ => {}
            }
        }

        if should_exit {
            ctx.exit();
        }

        x += vx * ctx.delta_time;
        y += vy * ctx.delta_time;

        if x - radius <= 0.0 || x + radius >= width as f32 {
            vx = -vx;
            x = x.clamp(radius, width as f32 - radius);
        }
        if y - radius <= 0.0 || y + radius >= height as f32 {
            vy = -vy;
            y = y.clamp(radius, height as f32 - radius);
        }

        ctx.clear_background(Color::BLACK);
        ctx.draw_circle(x, y, radius, Color::RED);
    });
}

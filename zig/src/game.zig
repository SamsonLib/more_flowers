const std = @import("std");
const r = @import("raylib");
const components = @import("components.zig").*;
const ecs = @import("ecs");

pub const Game = struct {
    pub const GameSettings = struct {
        width: i32,
        height: i32,
        title: [:0]const u8,
    };

    game_settings: GameSettings,
    allocator: std.mem.Allocator,
    reg: ecs.Registry,

    pub fn new(allocator: std.mem.Allocator, settings: GameSettings) Game {
        return .{
            .allocator = allocator,
            .game_settings = settings,
            .reg = ecs.Registry.init(allocator),
        };
    }

    pub fn init(self: Game) void {
        r.initWindow(self.game_settings.width, self.game_settings.height, self.game_settings.title);
    }

    pub fn deinit(self: Game) void {
        _ = self;
        r.closeWindow();
    }

    pub fn run(self: Game) !void {
        self.init();

        var reg = self.reg;
        var entity = &reg.create();

        &reg.add(&entity, components.Position{ .x = 0, .y = 0 });
        &reg.add(&entity, components.Velocity{ .x = 5, .y = 7 });

        while (!r.windowShouldClose()) {
            const dt = r.getFrameTime();
            _ = dt;

            r.beginDrawing();
            defer r.endDrawing();

            r.clearBackground(.black);
            r.drawRectangle(10, 10, 50, 50, .red);
        }
    }
};

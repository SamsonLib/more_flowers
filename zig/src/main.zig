const std = @import("std");
const r = @import("raylib");
const Game = @import("game.zig").Game;

pub fn main() !void {
    const allocator = std.heap.page_allocator;

    const game = Game.new(allocator, .{
        .width = 1280,
        .height = 720,
        .title = "",
    });
    defer game.deinit();

    try game.run();
}

a Monochrome Neobrutalist Breakout built entirely out of your existing DoD components (Breakable, ScreenBounds::BounceWalls, ScreenBounds::ClampX, ShapeRender, AudioPulse, particles::spawn_burst, and CollisionEvent).

Key Mechanics in This Prototype

1. Multi-Hit Bricks (Breakable + FillStyle shifts):
	• 3 HP (Armored): FillStyle::Inverted (solid black with white border)
	• 2 HP (Reinforced): FillStyle::Paper (off-white with hard shadow)
	• 1 HP (Fragile): FillStyle::Wireframe (transparent interior, crisp outline)
	• Every hit decrements hp, shifts the visual style, triggers a triangle particle burst, and scales pitch upward with your combo streak.
2. Angle-Based Paddle Deflection & Spin: Hitting the ball near the edges of the paddle deflects it at sharper angles (±65°), plus imparts subtle horizontal spin from the paddle's movement velocity (prb.vx * 0.18f).
3. Zero-Gravity Arena (gravity_y = 0.0f): Uses ScreenBounds::BounceWalls on the ball for crisp left/right/ceiling reflections and OutOfBoundsBottomEvent when a ball drops past the paddle.
-- The Second Encounter's iron cannon: its id, and TSE moved the view model.
local w = super()
w.id = 14
w.fire.size = 3
for _, step in ipairs(w.fire_steps) do
  if step.class == "cannonball" then
    step.size = "size" -- TSE cannonballs have a size
  end
end
w.view = { h = 2.5, p = 6, b = 0, x = 0.17, y = -0.3, z = -0.625, fov = 50, clip = 0.1, fx = 0.25, fy = -0.5 }
return w

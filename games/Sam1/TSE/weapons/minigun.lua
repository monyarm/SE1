-- TSE's minigun sounds start from the top, however far it has spun.
local w = super()
for _, list in ipairs({ "spin_up_steps", "spin_down_steps" }) do
  for _, step in ipairs(w[list]) do
    step.offset_spin, step.offset_spin_down = nil, nil
  end
end
return w

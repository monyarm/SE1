-- The Second Encounter's tommygun: deathmatch values TFE didn't have.
local w = super()
w.fire.jitter = { coop = 0.01, dm = 0.03 }
w.fire.size = { coop = 0.5, dm = 0 }
return w

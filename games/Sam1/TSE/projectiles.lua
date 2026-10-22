-- The Second Encounter's changes to the projectiles (see games/Sam1/projectiles.lua).
local projectiles = base_script()

projectiles.flame.speed = 25
projectiles.flame.fly_time = 1
projectiles.flame.damage = { coop = 10, dm = 4 }
projectiles.laser.fly_time = 3

return projectiles

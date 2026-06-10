-- Moon Ops — elimine drones hostis na Mare Tranquillitatis

local mission_time = 0.0
local drones_destroyed = 0
local total_drones = 8

function on_init()
    log("Moon Ops: neutralize os drones hostis — rifle laser (Mouse1)")
    log("Escudo regenera apos 3s | M = mapa tatico")
end

function on_update(dt)
    mission_time = mission_time + dt

    if mission_time > 20.0 and drones_destroyed == 0 then
        log("Dica: drones patrulham em orbita — aproxime-se para aggro")
    end

    if drones_destroyed >= total_drones and mission_time > 5.0 then
        if not mission_complete then
            mission_complete = true
            log("MISSAO CUMPRIDA — setor seguro!")
        end
    end
end

function on_drone_destroyed()
    drones_destroyed = drones_destroyed + 1
    log("Drone neutralizado! " .. drones_destroyed .. "/" .. total_drones)
end

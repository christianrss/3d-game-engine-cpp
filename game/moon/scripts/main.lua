-- Moon Ops — lógica de gameplay em Lua
-- Expanda aqui: missões, spawn de inimigos, diálogos, etc.

local oxygen_drain = 0.02

function on_init()
    log("Moon Ops Lua: missão Mare Tranquillitatis iniciada")
end

function on_update(dt)
    -- Dreno lento de oxigênio (HUD lê do componente C++; futuro: binding direto)
    if dt > 0 then
        oxygen_drain = oxygen_drain + dt * 0.001
    end
end

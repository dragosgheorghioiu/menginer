local script = {
    total_time = 0.0,
    
    speed = 5.0,
    amplitude = 0.5,
    base_size = 1.0 
}

function script.update(me, dt)
    script.total_time = script.total_time + dt
    local wave = math.sin(script.total_time * script.speed)
    local scale_factor = script.base_size + (wave * script.amplitude)

    api.set_scale(me, scale_factor, scale_factor, scale_factor)

    api.rotate(me, 0, 45 * dt, 0)
end

return script

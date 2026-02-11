local player = { speed = 5.0 }

function player.update(me, dt)
    local move = 0.0
    
    if api.is_key_down(Key.P) then
        api.translate(me, 0, 0, -player.speed * dt)
    end
    if api.is_key_down(Key.O) then
        api.translate(me, 0, 0, player.speed * dt)
    end

    local hit, other = api.check_collision(me)

    if hit then
        api.resolve_collision(me, other)
        
        print("Bonk! Hit wall.")
    end
end

return player

local script = {
    was_pressed = false
}

function script.update(me, dt)
    local is_pressed = api.is_key_down(Key.Space)

    if is_pressed and not script.was_pressed then
        print("Space bar was pressed!")
    end

    script.was_pressed = is_pressed
end

return script

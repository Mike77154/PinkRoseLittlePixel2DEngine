profile (ShoulderCombat) on (PlayerController):
    target: (player)

    camera: (ThirdPersonShoulder)
        side=right
        dist=2.2
        height=1.5
        fov=72
        lag=0.08

    movement: (CombatStrafe)
        relative=camera
        strafe=on
        turn=240

    input: (ShooterPad)

    state (aiming):
        camera:
            fov=58
            dist=1.9
        movement:
            speed=0.72

    state (sprint):
        camera:
            fov=80
            dist=3.1
        movement:
            speed=1.35

    rules:
        on (input.aim): _perform:execute_ (enter aiming)
        on (input.aim.off): _perform:execute_ (exit aiming)
        on (input.sprint): _perform:execute_ (enter sprint)
        on (cover.block_right): _perform:execute_ (camera.side=left)

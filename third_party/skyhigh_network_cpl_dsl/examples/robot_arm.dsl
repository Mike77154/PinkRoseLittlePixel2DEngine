profile (PickAndPlace) on (RobotController):
    target: (arm_01)

    sensor: (VisionCone)
        mode=tracking
        range=4.0
        fps=30

    actuator: (ServoArm)
        grip=open
        speed=0.5
        reach=1.2

    drive: (HolonomicBase)
        speed=1.0
        turn=90deg

    state (tracking):
        sensor:
            mode=lock
        actuator:
            speed=0.35

    state (grip_closed):
        actuator:
            grip=closed

    rules:
        on (vision.target_seen): _perform:execute_ (enter tracking)
        on (task.pick): _perform:execute_ (actuator.grip=closed)
        on (task.pick): _perform:execute_ (enter grip_closed)

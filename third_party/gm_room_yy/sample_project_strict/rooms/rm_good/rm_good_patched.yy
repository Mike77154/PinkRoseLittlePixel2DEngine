{
  "$GMRoom": "v1",
  "%Name": "rm_good",
  "creationCodeFile": "${project_dir}/rooms/rm_good/RoomCreationCode.gml",
  "inheritCode": false,
  "layers": [
    {
      "$GMRInstanceLayer": "v1",
      "%Name": "Actors",
      "depth": 0,
      "visible": true,
      "instances": [
        {
          "$GMRInstance": "v1",
          "%Name": "inst_enemy",
          "x": 96.0,
          "y": 48.0,
          "properties": [
            {
              "name": "hp",
              "value": 20
            }
          ],
          "propertyOverrides": [
            {
              "name": "speed",
              "value": 2
            }
          ],
          "objectId": {
            "%Name": "",
            "path": ""
          }
        },
        {
          "$GMRInstance": "v1",
          "%Name": "inst_controller",
          "x": 32.0,
          "y": 48.0,
          "creationCodeFile": "${project_dir}/rooms/rm_good/InstanceCreationCode_inst_controller.gml",
          "objectId": {
            "%Name": "",
            "path": ""
          }
        }
      ],
      "layers": []
    }
  ],
  "roomSettings": {
    "Width": 640,
    "Height": 360,
    "persistent": false
  },
  "instanceCreationOrder": [
    {"name":"inst_enemy","path":"rooms/rm_good/rm_good_patched.yy"},
    {"name":"inst_controller","path":"rooms/rm_good/rm_good_patched.yy"}
  ],
  "inheritCreationOrder": false
}

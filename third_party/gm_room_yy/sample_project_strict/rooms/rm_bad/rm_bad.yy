{
  "$GMRoom": "v1",
  "%Name": "rm_bad",
  "creationCodeFile": "${project_dir}/rooms/rm_bad/RoomCreationCode.gml",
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
          "%Name": "inst_missing_code",
          "x": 10,
          "y": 20,
          "hasCreationCode": true
        },
        {
          "$GMRInstance": "v1",
          "%Name": "inst_binary_ref",
          "x": 30,
          "y": 40,
          "creationCodeFile": "${project_dir}/rooms/rm_bad/InstanceCreationCode_inst_binary_ref.gml",
          "preCreationCode": "// generated elsewhere"
        }
      ],
      "layers": []
    }
  ],
  "instanceCreationOrder": [
    {"name": "inst_binary_ref", "path": "rooms/rm_bad/rm_bad.yy"},
    {"name": "inst_missing_code", "path": "rooms/rm_bad/rm_bad.yy"},
    {"name": "inst_stale", "path": "rooms/rm_bad/rm_bad.yy"}
  ],
  "inheritCreationOrder": true,
  "roomSettings": {
    "Width": 640,
    "Height": 360,
    "persistent": false
  }
}

# Data-Driven Objectives

An Unreal Engine 5.6 third-person sample. Open `DataObjective.uproject` and press Play in `ThirdPerson/Lvl_ThirdPerson`. Use WASD to move, the mouse to look, and Space to jump.

The baseline map, character, and input assets come from Epic Games' Third Person template.

## Define an objective

In the Content Browser, create a Data Asset using the Objective Data Asset class. Give it a stable objective ID and add tasks in the order they should run. Each task has a unique ID and one or more conditions, with either All or Any determining completion.

Give each condition a unique ID within its task and choose a gameplay event tag. An optional subject tag narrows which events count. Set an integer target for a count or a boolean target for a state.

## Publish objective events

Create a Data Asset using the Objective Event Channel class, then assign it to the objective and the gameplay actors that publish its events. Register the event and optional subject tags under Project Settings > Gameplay Tags.

After a gameplay action succeeds on the server, call the channel's Publish Event function in Blueprint or C++. Use an integer payload for a count or a boolean payload for a state. C++ listeners can subscribe with AddListener and should check the source actor's world, since Play In Editor sessions can share channel assets.

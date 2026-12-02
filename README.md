# Data-Driven Objectives

A C++ foundation for data-driven, replicated objectives in Unreal Engine 5.6.

I built this after working on objectives in Carnifall. I wanted somewhere to keep the C++ so I could reuse it the next time I needed a mission system. I put it in a small Third Person project so other people can try the setup and adapt it for their own games.

The code covers the objective runtime. You author the missions, gameplay triggers, and UI in the editor.

## What’s included

- `UObjectiveDataAsset` defines ordered tasks and their All or Any completion conditions.
- `UObjectiveEventChannel` carries tagged integer or boolean events from gameplay actors.
- `UObjectiveManagerComponent` advances the mission on the server and replicates the current task and progress from the Game State.
- `UObjectiveTrackerSubsystem` saves and restores the latest mission checkpoint in a local server save slot.

## Try it in the editor

Open `DataObjective.uproject` with Unreal Engine 5.6 and build it if prompted. Use `ThirdPerson/Lvl_ThirdPerson` to follow the setup below. The map, character, and input come from Epic Games’ Third Person template.

## Define an objective

In the Content Browser, create a Data Asset using the Objective Data Asset class. Give it a stable objective ID and add tasks in the order they should run. Each task has a unique ID and one or more conditions, with either All or Any determining completion.

Give each condition a unique ID within its task and choose a gameplay event tag. An optional subject tag narrows which events count. Set an integer target for a count or a boolean target for a state.

## Publish objective events

Create a Data Asset using the Objective Event Channel class, then assign it to the objective and the gameplay actors that publish its events. Register the event and optional subject tags under Project Settings > Gameplay Tags.

After a gameplay action succeeds on the server, call the channel's Publish Event function in Blueprint or C++. Use an integer payload for a count or a boolean payload for a state. C++ listeners can subscribe with AddListener and should check the source actor's world, since Play In Editor sessions can share channel assets.

## Run a mission in a level

1. Create a Blueprint derived from **Game State Base** and add an **Objective Manager** component. Use that Game State class in the Game Mode assigned to your level. For the stock Third Person level, you can make a child of `BP_ThirdPersonGameMode` and set its **Game State Class**.
2. In the Game State Blueprint, use **Switch Has Authority** on **Begin Play**. On the Authority branch, call **Start Objective** on the manager and assign an Objective Data Asset with at least one event channel.
3. In a gameplay actor Blueprint, reference the same event channel. Once the actor completes its gameplay action on the server, make an **Objective Event** with the matching tag, optional subject tag, and value. Call **Publish Event** on the channel and pass the actor as the source.

For example, a **Restore Communications** task could use All Conditions with two signal scans and one boolean uplink event. A following **Extract** task could use Any Condition with one boolean event for each route. In Blueprint, an overlap or interaction can publish each of these events.

Clients share mission progress. Event and subject tags match exactly, and only the current task receives progress. Integer deltas clamp between zero and the condition target. A boolean condition needs an explicit matching event, even when its target is false.

## Read objective state in Blueprint

Get the Objective Manager from the Game State. Bind to **On Objective Changed**, then read **Get Objective State** immediately and again on each notification. **Get Current Task** gives you the authored labels and conditions. The replicated state carries the mission status, task index, and progress in condition order. Completed missions retain the final task for display.

## Save and resume a checkpoint

On the server, get the **Objective Tracker Subsystem** and call **Save Latest Checkpoint** with the manager, a slot name, and an optional checkpoint label. Each save replaces that slot's previous mission state. **Load Latest Checkpoint** restores the mission and returns its checkpoint label. To resume on level startup, call **Load Latest Checkpoint** in the Authority branch of your Game State's **Begin Play**, and call **Start Objective** if the slot contains no usable save.

Open the gameplay map that uses the mission's event channels before loading a checkpoint. Keep the mission asset referenced by cooked content so the saved asset reference can resolve. A checkpoint restores the active or completed task by ID and remaps its progress by condition ID. Increment **Checkpoint Version** on the definition before releasing an incompatible mission edit.

# Changelog
All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

*Projects need an upgrade to be compatible with this version*

### Fixed
- Fixed icons not being licensed under Apache 2.0.
- Fixed memory leak in the `GraphUserVariablesDialog`.
- Fixed the scene menu not creating nodes when using the keyboard. - #365
- Fixed inconsistencies in the sorting of nodes in the scene menu. - #318
- Fixed the app's selection not updating correctly when duplicating or pasting a node. - #371
- Fixed node selection being unreliable and flickering when clicking nodes in the scene. - #371
- Fixed issues with expanding (ungrouping) some configurations of graphs. - #371
- __Internal__:
  - Fixed `DynamicNode::addInPort`/`addOutPort` not creating static ports when the corresponding dynamic struct containers are disabled for a dynamic node - #371

### Changed
- Scene menu now also filters by category. The first filtered item is default selected. - #318, 335
- Nodes may now be registered with multiple categories - #318
- The "Double Input" Node is now named "Number Input" - #365
- Graph's input and outports can now be managed on the Graph node itself or on the input and output providers. - #364
- Selecting a node in the graph editor will select the node in the explorer as well. - #371
- __Internal__:
  - `Node::PortInfo` is now the standalone class `NodePort`. - #370
  - Categories in the scene menu are now ordered by configurable order priorities instead of alphabetic ordering. - #318
  - ``DynamicNode::Option` is now `DynamicNode::DynamicNodeOption`, distinguishing user-*editable* from user-*manageable* ports (`NoUserEditableInput`, `NoUserManagedInput`, `HideAddPortDialogForInputs`, ...). Previous options are deprecated. - #371
  - `Graph` is now a `DynamicNode` whereas providers are no longer dynamic and are kept in sync by the corresponding graph node. - #371
  - `Graph` nodes now always have input and output providers with fixed node ids. For root graphs the providers are hidden. - #371
  - New nodes are assigned ids >= 64. Ids 0-63 are reserved for graph specific nodes such as input/output providers. - #371
  - Each graph is now executed by its own `GraphExecutionModel`. The functions `evaluateGraph(Graph&)`, `autoEvaluateGraph(Graph&)`, `evaluateNode(NodeUuid const&)`, `isNodeEvaluated(NodeUuid const&) and similar forward to submodels. Submodels are not created automatically, may cause different behvaior in edge cases. - #371
  - Nodes with the object flag `UserHidden` are no longer displayed in the scene (does not update dynamically). - #371
  - The global connection model (`Graph::globalConnectionModel`) is no longer a single coherant but  multiple DAGs for each graph level. - #371
  - Refactoring of `NodeUI`; uses new Order Priorities API of `GtObjectUI` in GTlab v2.1 - #371

### Added
- Selected nodes can now be "cut" using the corresponding shortcut (usually `Ctrl+X`). Cut-nodes are "greyed-out", similar to how cutting works for files and folders. Once the selection is pasted, the cut-objects are deleted. - #283
- The style of comments can be customized using a dedicated dialog that can be opened using the context menu of comments. This dialog allows changing the background color and text color, frame visibility, and text alignment. - #326
- The Graph User Variables Dialog can now be opened on any "User Constants" (`GraphUserVariablesInputNode`) Node - #360
- Introduced list types as a dedicated data type. All scalar data types now have a corresponding list type associated by default - #266
- New ports and existing dynamic ports can now be edited in a dedicated dialog that sets type-id (including list types), caption, caption visibility, and the optional flag. - #363
- __Internal__:
  - Added `Flags` wrapper class for enums with unsigned values instead of relying exclusively on bit-wise operations. - #371
  - Added `GraphBuilder::disconnect` methods. - #371
  - Added `GraphUI` for graph nodes and providers. - #371
  - Added overload to `Node::port`, accepting `PortType` and `PortIndex`. - #371
  - Added overload to `Node::portIndex`, accepting  `PortId` and returning `PortType` and `PortIndex` of the corresponding port. - #371
  - Added function `utils::synchronizeNewPorts` to synchronize new ports (adding, changing, removing) between a source node and an `AbstractGraphProvider` target node. - #371
  - Added API to register scene actions allowing modules to operate on a selection of nodes (using `NodeUI::registerSceneAction`) - #381

### Removed
- __Internal__:
  - Removed `Node::computingStarted` and `Node::computingFinished` signals. Use `Node::evaluated` instead. - #371

### Deprecated
- __Internal__:
  - Deprecated `NodeFactory::makeNode` in favour of `NodeFactory::tryMakeNode`, which returns `nullptr` instead of throwing if node creation fails. - #365
  - Deprecated `GraphConnectionModel::iterateNodes` and `iterateUniqueNodes`, replaced with `iterateNodeIds` and `iterateUniqueNodeIds`, same for `ConnectionData`. - #371
  - Deprecated `NodeDataFactory::validTypeIds`, use `registeredScalarTypeIds` or `registeredListTypeIds` isntead. - #371

### Known Issues
- Grouping and ungrouping nodes may behave flaky with the changes to the GraphExecutionModel and may require manual reevaluation in edge cases. - #371
- Evaluating nested graphs may not execute predecessor nodes correctly. - #371

## [0.15.1] - 2026-10-22

### Fixed
- Fixed sporadic crashes, while shutting down a detached executor - #352
- Fixed node and port highlighting when creating a draft connection - #362
- Fixed duplicate node creation from the context menu - #350
- Fixed invalid resource icons on Linux.
- Fixed connections to the `GraphUserVariablesInputNode` not being saved correctly.
- Fixed Windows exports for wrapper dependencies - #369

### Changed
- Added support for Qt 6 and GTlab 2.1.

## [0.15.0] - 2025-10-27
*This release is not ABI compatible with `0.14.0` and introduces small API changes*

### Added
- Nodes can now be collapsed using the node's context menu. Collapsed nodes only consist of the node's header, reducing visual clutter. - #282
- Comments can now be embedded into a graph scene. Comments may either be standalone or may be linked to nodes using the comment's context menu. Comments support markdown. - #65
- Shortcut `CTRL+A` can now be used to select all objects in a scene - #292
- A graph can now be duplicated within the explorer using its context menu or using the shortcut `CTRL+D` in the explorer. - #291
- Introduced so-called User Variables which behave like environment variables per graph hierarchy. These can be edited using the `Edit` menu in the graph view. - #294
- Added a simple drop shadow effect to nodes. - #304
- Added Undo/Redo commands for pausing a node, renaming a node, and adding dynamic ports. Known bug: when deleting dynamic ports, their connections are not restored with an undo yet (#316). - #322, #315
- Added Undo/Redo commands for resizing a node or comment. - #290, #306
- *Internal:* Added support for scope object, that allows executing graphs with a custom source datatree. - #32

### Changed
- Copying nodes will now always copy connections inbetween the selected nodes, regardless of whether the connections were selected or not. - #289
- `CTRL`-Clicking on a node that is already selected now unselects the node, thus making selections behave more intuitively. - #295
- *Internal:* Moved utility functions from `intelli/globals.h` to `intelli/utilities.h`. - #289
- *Internal:* Implemented standardized copy, move, and group functions in `intelli/graphutilities.h`. - #289
- *Internal:* Node widgets should now be registered via the node's `NodeUI` class. - #89

### Fixed
- Fixed a bug where small mouse movements would not cause the widget to resize. - #288
- Fixed theme not updating graph view, scene, and nodes correctly. - #301
- Fixed a bug where deleting ports of input/output providers would result in an undefined/unstable internal node state. - #323
- The graph editor now updates its title when the associated graph changes its object name. - #322
- *Internal:* `GraphBuilder` now also allows creating connections between ports with different but compatible type ids.

## [0.14.0] - 2025-04-04
*This release is considered ABI compatible with `0.13.0`*

### Added
- Added dummy nodes that are created for missing node classes (dummy objects). Dummy nodes allow to view graphs with unknown nodes and allow the deletion of these nodes. - #107

### Changed
- Moving a node now creates an undo command. - #41

### Fixed
- Fixed `Node::evaluated` being triggered twice per evaluation. - #278
- Fixed instantiation of outgoing connections when grouping nodes. - #277
- Fixed slider input mode for number input nodes not committing value. - #272
- The overlay buttons in a graph scene no longer create undo/redo commands. - #271
- Nodes that have the `UserDeletable` flag set, can no longer be deleted. A popup is displayed to notify the user in such a case. Custom delete actions are used, if the shortcut of an UI action matches the delete shortcut. - #270
- Connections to unknown nodes are no longer deleted upon loading a project with missing modules/unknown nodes. - #107

## [0.13.0] - 2025-03-19
*This release is not ABI compatible with `0.12.0` and may break API*

### Added
- Subgraphs can now also be expanded, thus allowing to "ungroup" subgraphs previously created. - #64
- Allowed nodes to be marked as deprecated. Deprecated nodes should be replaced as soon as possible as a future release may remove the node entirely. - #225
- Nodes can now have a "display icon" that is drawn in the node header. - #236

### Changed
- Major refactoring of the graph execution model. A single execution model is used to manage and evaluate the entire graph hierarchy, improving the handling of nested graphs and fixing previously unhandled edge cases. Additionally a helper object returned by the execution model when executin nodes/graphs is now more capable, allowing the registration of async callback functions. - #112
- IntelliGraph specific compile flags were renamed; node's size and position properties are now always hidden unless the associated compiler flag is set. - #205
- Most inputs nodes have been refactored and streamlined. Duplicate nodes have been removed. - #224

### Fixed
- Fixed an error when creating and loading a project with an empty IntelliGraph package in GTlab 2.1.0 - #193
- Fixed potential crashes when deleting instances of `ObjectData` that were created in a separate thread. - #112
- Fixed port captions spanning multiple words being truncated. - #212
- The graph view should now remember more consistently whether a graph should be auto-evaluated. - #112
- If a node fails to evaluate all successor nodes are invalidated and marked as failed as well. - #221
- Fixed menus of embedded widgets not beeing displayed outside of the node's bounding rect.

## [0.12.0] - 2024-09-24
### Added
- Allowed nodes and ports to have custom tooltips. - #110

### Changed
- The PortId-generation of output- and input-providers had to be reworked, thus nested graphs imported from old version of this module are missing connections - #111 
- API: Refactored the "connection model" and provided leaner and more flexible access to connection data of nodes. This change may improve general performance of large graphs. - #111
- API: One can now access a "global connection model" as well, in which an entire graph hierarchy is flattened. To access nodes one has to use `uuid`- property of nodes. - #111

### Fixed
- Fixed hidden ports being rendered incorretly. Hidden ports are still accessible through a port id and port index. - #111
- API: Fixed `portConnected` and `portDisconnected` being emitted incorrectly. - #114

### Removed

## [0.11.0] - 2024-07-22
### Added
- Added the option to snap nodes to the grid. - #44
- Added node to execute calculators. The calcualtors must be registered beforehand as not all calculators may work properly. - #92
- Added nodes for obtaining a file handle that can be used to read from or write to a file. - #101
- Added project info node to access project specific properties. - #101
- Added generic node to display text. Supports multiple synatx highlighters. - #101

### Changed
- Updated rendering of the grid to show minor and major grid lines. - #95
- Updated highlighting of nodes, connections, and ports when creating a draft connection to further emphasize compatibilities. - #94
- Allowed nodes be resized horizontally only if desired. - #101
- Changed the memento node to output a memento instead of displaying an objects memento. - #101
- It is now possible to register conversions for node data types. This allows to connect different node data types. - #77

### Fixed
- Fixed pop-up window when starting GTlab. - #93
- Fixed compatible ports sometimes not beeing highlighted correctly when creating a draft connection. - #94
- Updating the type of a port will now check if associated connections are still valid and remove incompatible connections. - #78

### Removed
- Removed `StringListData` and its node. - #80

## [0.10.4] - 2024-06-18
### Fixed
- Fixed bad logging behaviour 

## [0.10.3] - 2024-04-09
### Fixed
- Fixed a crash when grouping nodes and reverting the action, while the subgraph is opened. - #87
- Clicking the widget of a node will now also select the object application wide and thus update the properties dock. - #88

## [0.10.2] - 2024-04-08
### Changed
- Reduced and updated logging output. - #85

### Removed
- Removed `IntegerData` in favor of `IntData`. This might lead to breaking changes in existing graphs. - #86

## [0.10.1] - 2024-04-08
### Changed
- Updated visuals of nodes and connections - #67
- Grid state will now be saved per graph instead globally - #67
- Clicking a widget will now select the node - #67
- Connections that share the same out node and out port are merged when grouping nodes - #67

### Added
- Added entry to the scene menu to center the scene - #67
- Added entry to the scene menu to cycle through multiple connection styles (straight, cubic, rectangle). The connection shape is saved persistently per graph. - #67
- Added tooltips to Node Ports and EvalState-Visualizer. - #67

### Fixed
- Fixed imprecise port hit registration - #67
- Fixed Node Size and Position now beeing hidden in non-dev mode - #79

## [0.9.0] - 2024-03-27
### Changed
- Position and Size Properties are now hidden for Nodes in non-dev-mode - #54
- Graphs are no longer auto-evaluating by default and will remember the last state they where in. The property `Is Node Active` of the Graph can be used to enable/disable auto-evaluation. #61

### Added 
- Integrated a traffic light system, to denote the state of the node: Green = Evaluated and Valid Outputs; Yellow = Not Evaluated; Red = Invalid data at output (Execution not successful). - #56
- A dedicated button has been added to Graph View, which can be used to enable/disable auto-evaluation. - #61

### Fixed
- Fixed random crashes when deleting a node with widgets - #76
- Fixed evaluation of graphs when input provider is not connected to output provider - #75

## [0.8.0] - 2024-02-19
### Added
- Add some basic data types and their source nodes - #57
- Add invokable functions to make node data accessable in python scripts - #58
- DynamicNodes can now be assigned whitelists, allowing to add ports of certain types - #59

## [0.7.2] - 2023-11-23
### Changed
- Update of the cmake configuration to use code in other projects - #50

## [0.7.1] - 2023-11-22

First official release

### Added
- Caption may be renamed using the properties dock widget
- Added group nodes, that allows for nested intelli graphs. Group nodes can be created using the context menu of a node selection and may be opened using a double click. - #5
- Nodes can be unique effectively existing only once within an intelli graph. Unique nodes will be highlighted - #18
- Nodes will now remember and restore their size - #11
- Nodes will now have the same context menu as in the explorer. Additional actions for grouping oder deleting selected nodes have been added. In addition ports can have their own context menus - #19
- Node UI actions may be triggered using the registered shortcuts inside the graph view - #24
- `intelli::DynamicNode` that allows the user to add/remove ports at runtime and store added ports persistently - #21
- Nodes can be toggled between automatic and manual evaluation - #27
- Nodes will be saved in separate project files (`<project_dir>/intelli`) - # 22

### Changed
- Lots of internal refactoring, better stability and ease of use - #8
- By default each node will be executed in parallel - #21
- The widgets of nodes can now recieve mouse wheel events - #13
- Sorted entries in node scene menu - #46
- Implemented own execution model to handle evaluations of nodes. Nodes will now only be evaluated once all inputs are valid, reduces redundant/multiple evaluations of a single node - #28

### Fixed
- Nodes that are not deletable in the explorer, can no longer be deleted using the editor - #4
- Adding and editing a port caption at runtime will resize the node properly - #14
- Undo/Redo will are now merged and no longer devided into many undo/redo commands -16

## [0.1.0] - 2023-06-06
### Added
 - First release

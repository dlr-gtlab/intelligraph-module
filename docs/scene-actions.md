# Scene Actions

Scene actions are entries of the context menu that appear when right-clicking one or more objects in a graph scene.
In contrast to the object actions of `GtObjectUI`, a scene action receives the **complete selection**, so it can operate on more than one node or comment at once.
The connections inbetween nodes must be derived manually from the selection.

IntelliGraph uses this mechanism for its own entries (*collapse*, *uncollapse*, *group* and *expand subgraph*), and modules may add their own.

## Registering an Action

> [!NOTE]
> Include `intelli/gui/nodeui.h`. It provides `intelli::GraphSceneAction`, `intelli::GraphSceneActionRef` and `intelli::GraphSceneActionContext`.

`registerSceneAction` is a `protected` static function of `intelli::NodeUI`, so actions are registered from within a (derived) `NodeUI` class and is expected to happen in its constructor.
The registry is shared by all scenes of the session, there is no per-scene registration:

```cpp
using namespace intelli;

class MyNodeUI : public NodeUI
{
public:

    MyNodeUI()
    {
        registerSceneAction("mypackage.alignNodes", // unique id
                            tr("Align nodes"),      // menu text
                            alignNodes)             // method to execute
            .setIcon(gt::gui::icon::layers())
            .setVisibilityMethod(canAlign);
    }

private:

    static void alignNodes(View<InteractableGraphicsObject*> selection,
                           GraphSceneActionContext& ctx);

    static bool canAlign(View<InteractableGraphicsObject const*> selection,
                         GraphSceneActionContext const& ctx);
};
```

> [!NOTE]
> Registration is global, permanent and only allowed from the main thread. 
> Configure the action in the same statement - see [Handle Lifetimes](#handle-lifetimes).

```cpp
NodeUI::registerSceneAction(id, text, method)      // returns GraphSceneActionRef
NodeUI::registerSceneActionSeparator(id)           // adds a separator
NodeUI::sceneActions()                             // View of all registered actions
NodeUI::sceneAction("mypackage.alignNodes")        // GraphSceneAction const*, null if unknown

action.isNull()                                    // registration failed (empty or duplicate id)
if (action) { ... }                                // same check using the bool conversion
action.setIcon(QIcon)                              // menu icon
action.setVerificationMethod(method)               // false -> entry is shown but disabled
action.setVisibilityMethod(method)                 // false -> entry is hidden
```

An action with an empty text or without a method is treated as a separator.
Ids must be non-empty and are only registered once - a second registration of the same id is ignored and yields a null `GraphSceneActionRef`.
Prefer a staitc initialization mechanism like an immediately invoked lambda to always registers scene actions just once:

```cpp
MyNodeUI()
{
    static auto const initOnce = []() {
        registerSceneAction("mypackage.alignNodes",
                            tr("Align nodes"),
                            alignNodes)
            .setIcon(gt::gui::icon::layers())
            .setVisibilityMethod(canAlign);
        return 0;
    }()
}
```


### Handle Lifetimes

`sceneActions()` returns a non-owning view and `sceneAction()` a pointer into the registry.
Both return values and any previously returned `GraphSceneActionRef` may be invalidated by the next call to `registerSceneAction`.
Configure an action while you register it, and use `sceneAction(id)` if you need access at a later point.
Register scene actions ideally only once in your derived `NodeUI` class' constructor.

### Built-In Scene Actions

The following ids are reserved by IntelliGraph. They are always registered before any module action and are therefore always at the top of the menu:

- `intelli.uncollapse` - uncollapses all selected objects
- `intelli.collapse` - collapses all selected objects
- `intelli.groupSelection` - moves the selection into a new subgraph
- `intelli.expandSelection` - expands the selected subgraph

Prefix your own ids with your module name to avoid collisions with other modules.

> [!NOTE]
> The built-in actions cannot be replaced or removed

## The Action Method

The method is called with the current selection and a context object:

```cpp
using ActionMethod       = std::function<void (View<InteractableGraphicsObject*>,
                                               GraphSceneActionContext&)>;
using VerificationMethod = std::function<bool (View<InteractableGraphicsObject const*>,
                                               GraphSceneActionContext const&)>;
using VisibilityMethod   = std::function<bool (View<InteractableGraphicsObject const*>,
                                               GraphSceneActionContext const&)>;
```

The selection may contain any kind of scene object. Use `NodeUI::filterSelection<T*>` to iterate over a certain type only:

```cpp
void MyNodeUI::alignNodes(View<InteractableGraphicsObject*> selection,
                          GraphSceneActionContext& ctx)
{
    auto nodes = filterSelection<NodeGraphicsObject*>(selection);
    if (nodes.empty()) return;

    auto cmd = gtApp->makeCommand(&ctx.graph(), QObject::tr("Align nodes"));
    Q_UNUSED(cmd);

    ctx.selectNewObject(); // select objects created from now on until action finalizes

    for (NodeGraphicsObject* node : nodes)
    {
        ...
    }
}
```

> [!NOTE]
> The scene does not create an undo command for you. Create a scoped command with `gtApp->makeCommand(&ctx.graph(), text)`. It is finalized when it goes out of scope.

### The Context

`GraphSceneActionContext` is a handle to the scene that invoked the action. It is neither copyable nor movable and is **only valid during the callback** - do not store it or capture it into a deferred lambda.

```cpp
ctx.graph()                  // parent graph of the selection (mutable, only on a non-const context)
ctx.graph() const            // read-only access
ctx.selectNewObject(bool)    // select objects added from now on (off by default), call before adding
ctx.clearSelection()         // clear the selection (also drops pending cut markers)
```

By default, objects created by an action are neither selected nor is the application's selection updated. Call `ctx.selectNewObject()` before creating them if the user should continue working on the new objects.

### Visibility and Verification

Both methods are called while the menu is being built and receive a const selection and a const context, so they cannot (and should not) modify the graph through them.
Return `false` from the visibility method to hide the entry and return `false` from the verification method to disable it.

```cpp
.setVisibilityMethod(canDeleteSelection &&
                     [](auto const& selection, auto const&)
                     { return selection.size() <= 10; });
```

What to keep in mind:

- **Ordering**: contributed actions are shown above IntelliGraph's *Delete selected Objects* entry, in registration order. Sorting is not supported yet.
- **Pointers**: the selection contains raw pointers to graphics items that are only valid during the callback. Never store them. Use `objectUuid()` for anything you want to pass out of the action.
- **Single object selections**: your action is also offered when only one object is selected - the object's own menu entries are simply appended below yours. Guard against an unexpected selection in both your predicate and your method.

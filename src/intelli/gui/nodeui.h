/*
 * GTlab IntelliGraph
 *
 *  SPDX-License-Identifier: BSD-3-Clause
 *  SPDX-FileCopyrightText: 2024 German Aerospace Center
 *
 *  Author: Marius Bröcker <marius.broecker@dlr.de>
 */

#ifndef GT_INTELLI_NODEUI_H
#define GT_INTELLI_NODEUI_H

#include <intelli/gui/portuiaction.h>
#include <intelli/gui/graphsceneaction.h>
#include <intelli/proxyiterator.h>
#include <intelli/exports.h>
#include <intelli/flags.h>

#include <gt_objectui.h>

#include <functional>

class QGraphicsWidget;

namespace intelli
{

class Node;
class NodeUIData;
class NodeGeometry;
class NodePainter;
class NodeGraphicsObject;
class Graph;
class DynamicNode;

class GT_INTELLI_EXPORT NodeUI : public GtObjectUI
{
    Q_OBJECT

public:

    template <typename... Args>
    class BaseActionChainOperator;
    using NodeActionChainOperator  = BaseActionChainOperator<GtObject*>;
    using PortActionChainOperator  = BaseActionChainOperator<Node*, PortType, PortIndex>;
    using SceneActionChainOperator = BaseActionChainOperator<View<InteractableGraphicsObject const*>,
                                                             GraphSceneActionContext const&>;

    /// pointer type for widget factory
    using QGraphicsWidgetPtr = std::unique_ptr<QGraphicsWidget>;

    /// central widget factory, see `NodeUI::centralWidgetFactory` for more
    /// details
    using WidgetFactoryFunction =
        std::function<std::unique_ptr<QGraphicsWidget> (Node& source, NodeGraphicsObject& object)>;

    /// forward action method for port action
    using PortActionFunction [[deprecated("Alias deprecated in 0.16.0")]]
        = typename PortUIAction::ActionMethod;

    /// custom deleter signature
    using CustomDeleteFunctor = std::function<bool (Node*)>;
    /// function signature to check if deleter is applicable
    using EnableCustomDeleteFunctor = std::function<bool (Node const*)>;

    /// enum denoting the order priorities for the default node actions.
    /// Only relevant for GTlab version 2.1.
    struct NodeOrderPriority
    {
        enum Value : int
        {
            /// Denotes 'execute once', 'set active', 'set inactive', etc. actions
            EvaluationAction = 0,
            /// Denotes node sepcific actions
            CustomAction = 5,
            /// Denotes actions modifying ports
            PortAction = 10,

            BeforeEvaluationActions = EvaluationAction - 1,
            AfterEvaluationActions = EvaluationAction + 1,

            BeforeCustomActions = CustomAction - 1,
            AfterCustomActions = CustomAction + 1,

            BeforePortActions = PortAction - 1,
            AfterPortActions = PortAction + 1,
        };
    };

    /// Option enum, can be used to deactivate certain default actions
    enum Option : unsigned
    {
        NoOption = 0,
        NoDefaultNodeActions = 1 << 0,
        NoDefaultPortActions = 1 << 1,
        NoDefaultActions     = NoDefaultNodeActions | NoDefaultPortActions,
        NoRenameOption       = 1 << 2,
        NoDynamicPortActions = 1 << 3,
        UserOption = 1 << 10,
    };
    using Options = UFlags<Option>;

    Q_INVOKABLE NodeUI(Options options = NoOption);
    NodeUI(NodeUI const&) = delete;
    NodeUI(NodeUI&&) = delete;
    NodeUI& operator=(NodeUI const&) = delete;
    NodeUI& operator=(NodeUI&&) = delete;
    ~NodeUI() override;
    
    /**
     * @brief Returns a painter object, used to paint the graphics object
     * given the node geomtry. Can be used to override the default
     * implementation.
     * @param object Graphics object on which the painter should operate
     * @param geometry Node geometry which defines the position and size of
     * ports, the caption etc.
     * @return Node painter object
     */
    virtual std::unique_ptr<NodePainter> painter(NodeGraphicsObject const& object,
                                                 NodeGeometry const& geometry) const;

    /**
     * @brief Returns a geomtry object, used to tell graphics object where
     * ports, the caption etc. are placed. Can be used to override the default
     * implementation.
     * @param node Node to operate on
     * @return Node geometry object
     */
    virtual std::unique_ptr<NodeGeometry> geometry(NodeGraphicsObject const& object) const;

    /**
     * @brief Returns an ui-data object. This object hold various properties
     * and is used to customize behavior and rendering.
     * @param node Node
     * @return node ui data
     */
    std::unique_ptr<NodeUIData> uiData(Node const& node) const;

    /**
     * @brief Returns the custom delete action for `node`
     * @param node Node
     * @return Delete function for `node`
     */
    CustomDeleteFunctor customDeleteAction(Node const& node) const;

    /**
     * @brief Icon for the object (in the explorer)
     * @param obj Object
     * @return icon
     */
    QIcon icon(GtObject* obj) const override;

    /**
     * @brief Icon to display in the header of the node (in the graph view)
     * @param node Node
     * @return icon
     */
    virtual QIcon displayIcon(Node const& node) const;

    /**
     * @brief Returns the widget factory for the given node object. The factory
     * recieves instances of `Node`and `NodeGraphicsObject` as arguments and
     * should return a `QGraphicsWidget`. If a `QWidget` is needed wrap it using
     * `NodeUI::convertToGraphicsWidget`.
     *
     * Regarding the arguments of the factory:
     *  - `source` is the node that the widget is designed for. As such, it
     *  should be used for setting up the widget.
     *  - `object` is the graphics object the widget will be embedded into.
     *  The object is alo associated with a node, but this node may be different
     *  from `source`. This might be case if the widget is embedded into another
     *  graphics object of a node. The graphics object should many be used for
     *  accesing the painter or similar settings.
     * @param node Node object, that determines which factory should be
     * registered. Should not be used within the factory.
     * @return Widget factory
     */
    virtual WidgetFactoryFunction centralWidgetFactory(Node const& node) const;

    /**
     * @brief Converts a QWidget into a QGraphicsWidget. Updates the palette
     * to match the node's style.
     * @param widget Widget to convert
     * @param object Graphics object the widget will be embedded into
     * @return
     */
    GT_NO_DISCARD
    static QGraphicsWidgetPtr convertToGraphicsWidget(std::unique_ptr<QWidget> widget,
                                                      NodeGraphicsObject& object);

    /**
     * @brief Returns the list of mdi items to open the object with
     * @param obj Object to open
     * @return Class names of compatible mdi items
     */
    QStringList openWith(GtObject* obj) override;

    /**
     * @brief Returns the list of all port actions registered
     * @return Port actions
     */
    View<PortUIAction> portActions() const noexcept;

    /**
     * @brief Returns a view on the registered scene actions. Registering a new
     * scene action will cause this view to invalidate.
     * @note Must be called from main thread only.
     * @return Scene actions
     */
    static View<GraphSceneAction> sceneActions() noexcept;

    /**
     * @brief Returns the scene action registered with the given `id`.
     * @note Must be called from main thread only.
     * @param id Id of the scene action
     * @return Scene action belonging to ID `id`. Null if not found.
     */
    static GraphSceneAction const* sceneAction(const QByteArray& id) noexcept;

    /**
     * @brief Opens the Edit-User-Variables-Dialog for the root graph `obj`.
     * @param obj Object must be root graph.
     */
    static void editUserVariables(GtObject* obj);

    /// Helper proxy to view graphics items of a particular type
    template<typename T, typename Iter_t>
    struct GraphicsObjectProxy;

    /// creates a leightweight view to iterate of objects of `T`
    template<typename T, typename = std::enable_if_t<!std::is_const<std::remove_pointer_t<T>>::value>>
    static auto filterSelection(View<InteractableGraphicsObject*> selection);
    template<typename T, typename = std::enable_if_t<std::is_const<std::remove_pointer_t<T>>::value>>
    static auto filterSelection(View<InteractableGraphicsObject const*> selection);

protected:

    /** HELPERS FOR VERFIY AND VISBILITY FOR NODE ACTIONS **/

    /**
     * @brief Casts the object to a node object. Can be used for validation
     * @param obj Object to cast
     * @return node object (may be null)
     */
    static Node* toNode(GtObject* obj);
    static Node const* toConstNode(GtObject const* obj);

    /**
     * @brief Casts the object to an intelligraph object. Can be used for
     * validation
     * @param obj Object to check
     * @return intelligraph object (may be null)
     */
    static Graph* toGraph(GtObject* obj);
    static Graph const* toConstGraph(GtObject const* obj);

    /**
     * @brief Casts the object to a dynamic node object. Can be used for
     * validation
     * @param obj Object to cast
     * @return node object (may be null)
     */
    static DynamicNode* toDynamicNode(GtObject* obj);
    static DynamicNode const* toConstDynamicNode(GtObject const* obj);

    /// chain operator to check if object is a node
    static NodeActionChainOperator const isNode;
    /// chain operator to check if object is a graph
    static NodeActionChainOperator const isGraph;
    /// chain operator to check if object is a root graph
    static NodeActionChainOperator const isRootGraph;
    /// chain operator to check if object is a dynamic node
    static NodeActionChainOperator const isDynamicNode;
    /// chain operator to check if node is active
    static NodeActionChainOperator const isNodeActive;
    /// chain operator that check if a node is of a specific type
    template <typename T>
    static NodeActionChainOperator isDerivedOf();

    /** NODE ACTIONS **/

    /**
     * @brief Prompts the user to rename the node
     * @param obj Object to rename
     */
    static void renameNode(GtObject* obj);

    /**
     * @brief Triggers the execution of a node
     * @param obj
     */
    static void executeNode(GtObject* obj);

    /** PORT ACTIONS **/

    /**
     * @brief Adds a port action and returns a reference to the added action,
     * which can be used to customize the action. Reference may become invalid
     * if another port action is added.
     * @param actionText Text of action
     * @param actionMethod Method to execute
     * @return Reference to port action
     */
    PortUIAction& addPortAction(QString actionText,
                                PortUIAction::ActionMethod actionMethod);

    /**
     * @brief Adds a separator for the port context menu
     */
    void addPortSeparator();

    /**
     * @brief Prompts the user and adds an input port to the given dynamic node
     * @param obj
     */
    static void addDynamicInPort(GtObject* obj);

    /**
     * @brief Prompts the user and adds an output port to the given dynamic node
     * @param obj
     */
    static void addDynamicOutPort(GtObject* obj);

    /**
     * @brief Prompts the user to edit the given dynamic port
     * @param obj
     * @param type
     * @param idx
     */
    static void editDynamicPort(Node* obj, PortType type, PortIndex idx);

    /**
     * @brief Deletes a dynamic port
     * @param obj
     * @param type
     * @param idx
     */
    static void deleteDynamicPort(Node* obj, PortType type, PortIndex idx);

    /** HELPERS FOR VERFIY AND VISBILITY ON PORT ACTIONS **/

    static PortActionChainOperator const isInputPort;
    static PortActionChainOperator const isOutputPort;
    static PortActionChainOperator const isDynamicPort;

    /** DELETERS **/

    /**
     * @brief Allows to register a dedicated delete action that will be called
     * when invoked by the user (i.e. in a GraphicsScene instance).
     * @param actionText Name of the delete action
     * @param deleteFunctor Deletion action
     * @param isDeletable Functor that yields whether the delete action is
     * enabled.
     */
    void addCustomDeleteAction(QString const& actionText,
                               CustomDeleteFunctor deleteFunctor,
                               EnableCustomDeleteFunctor isDeletable);

    /**
     * @brief Overload, that uses a default name for the delete action.
     * @param deleteFunctor Deletion action
     * @param isDeletable Functor that yields whether the delete action is
     * enabled.
     */
    void addCustomDeleteAction(CustomDeleteFunctor deleteFunctor,
                               EnableCustomDeleteFunctor isDeletable);

    /** SCENE ACTION REGISTRY **/

    /**
     * @brief Registers a scene action, allowing to operate on a selection
     * of nodes and other scene items. Invalidates the view of
     * `sceneActions` and the returned pointer of `sceneAction`.
     *
     * @note Must be called from main thread only.
     * @param id Id of the action. Must not be empty. The `id` is used to
     * identify a scene action so its registered once only.
     * @param text Action's text
     * @param method Action's method
     * @return Scene action. Check if action is null to assert if registration
     * failed.
     */
    static GraphSceneActionRef registerSceneAction(
        QByteArray id, QString text, GraphSceneAction::ActionMethod method);

    /**
     * @brief Add separator to scene action. Invalidates the view of
     * `sceneActions` and the returned pointer of `sceneAction`.
     * @param id Id of the separator. Must not be empty
     */
    static void registerSceneActionSeparator(QByteArray id);

    /// collapses/uncollapses all selected graphic items
    static GraphSceneAction::ActionMethod collapseGraphicsItem(bool doCollapse);

    /// groups the selected graphic items
    static void groupSelection(View<InteractableGraphicsObject*> selection,
                               GraphSceneActionContext& ctx);

    /// expands the selected graphic items
    static void expandSelection(View<InteractableGraphicsObject*> selection,
                                GraphSceneActionContext& ctx);

    /// Checks whether any selected object is collapsed
    static SceneActionChainOperator const someCollapsed;
    /// Checks whether any selected object is uncollapsed
    static SceneActionChainOperator const someUncollapsed;
    /// Checks all selected objects can be deleted
    static SceneActionChainOperator const canDeleteSelection;

private:

    struct Impl;
    std::unique_ptr<Impl> pimpl;

    static bool deleteDummyNode(Node* node);

    /**
     * @brief Checks if node can be renamed (i.e. node should be valid but not unique)
     * @param obj Object to check
     * @return is object renamable
     */
    static bool canRenameNodeObject(GtObject* obj);

    /**
     * @brief helper method for setting the active flag of a node
     * @param obj
     */
    template <bool State>
    static void setActive(GtObject* obj) { setActive(obj, State); }

    /**
     * @brief sets the active flag of a node
     * @param obj Node to set the flag of
     * @param state New active state
     */
    static void setActive(GtObject* obj, bool state);

    static void initBuiltInSceneActions() noexcept;

    static NodeActionChainOperator const isDummyNode;
    static SceneActionChainOperator const canGroupSelection;
    static SceneActionChainOperator const canExpandSelection;
};

template <typename ...Args>
class NodeUI::BaseActionChainOperator
{
    using NodeActionVerifyMethod = std::function<bool(Args...)>;

    NodeActionVerifyMethod f;

public:

    BaseActionChainOperator(NodeActionVerifyMethod m) : f(std::move(m)) {}

    inline NodeActionVerifyMethod& get() & { return f; }
    inline NodeActionVerifyMethod&& get() && { return std::move(f); }
    inline NodeActionVerifyMethod const& get() const& { return f; }

    /// AND operator
    template <typename Functor>
    inline BaseActionChainOperator operator&&(Functor fOther) const
    {
        return {
            [a = f, b = std::move(fOther)](Args... args){
                return a(args...) && b(args...);
            }
        };
    }
    /// OR operator
    template <typename Functor>
    inline BaseActionChainOperator operator||(Functor fOther) const
    {
        return {
            [a = f, b = std::move(fOther)](Args... args){
                return a(args...) || b(args...);
            }
        };
    }
    /// NOT operator
    inline BaseActionChainOperator operator!() const
    {
        return {
            [a = f](Args... args){
                return !a(args...);
            }
        };
    }
    /// call operator
    inline bool operator()(Args... args) const { return f(args...); }
    /// cast operator
    inline operator NodeActionVerifyMethod() const& { return f; }
    inline operator NodeActionVerifyMethod&&() && { return std::move(f); }
};

template<typename T>
NodeUI::NodeActionChainOperator
NodeUI::isDerivedOf()
{
    return {
        [](GtObject* object){
            return qobject_cast<T>(object);
        }
    };
}

template<typename T, typename Iter_t>
struct NodeUI::GraphicsObjectProxy
{
    using Iter = Iter_t const*;
    Iter end{};

    using value_type = T;
    using reference  = value_type;
    using pointer    = value_type;

    /// find first entry
    void init(Iter& i)
    {
        if (end && i != end && !graphics_cast<T>(*i))
        {
            advance(i);
        }
    }

    /// Return item as target type
    reference get(Iter& i)
    {
        return static_cast<T>(*i);
    }

    /// Advance iterator by finding next entry of type T
    void advance(Iter& i)
    {
        while (i != end)
        {
            ++i;
            if (i != end && graphics_cast<T>(*i)) break;
        }
    }
};

template<typename T, typename>
auto
NodeUI::filterSelection(View<InteractableGraphicsObject*> selection)
{
    return makeProxy(selection,
                     GraphicsObjectProxy<T, InteractableGraphicsObject*>{selection.end()});
}

template<typename T, typename>
auto
NodeUI::filterSelection(View<InteractableGraphicsObject const*> selection)
{
    return makeProxy(selection,
                     GraphicsObjectProxy<T, InteractableGraphicsObject const*>{selection.end()});
}

} // namespace intelli

#endif // GT_INTELLI_NODEUI_H

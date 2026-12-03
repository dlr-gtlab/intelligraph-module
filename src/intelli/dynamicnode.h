/*
 * GTlab IntelliGraph
 *
 *  SPDX-License-Identifier: BSD-3-Clause
 *  SPDX-FileCopyrightText: 2024 German Aerospace Center
 *
 *  Author: Marius Bröcker <marius.broecker@dlr.de>
 */

#ifndef GT_INTELLI_DYNAMICNODE_H
#define GT_INTELLI_DYNAMICNODE_H

#include <intelli/node.h>

class GtPropertyStructInstance;

namespace intelli
{

/**
 * @brief The GtIntelliGraphDynamicNode class.
 * Extends the basic GtIntelliGraphNode class with the feature to store
 * ports, that have been added at runtime persistently.
 */
class GT_INTELLI_EXPORT DynamicNode : public Node
{
    Q_OBJECT

public:

    ~DynamicNode() noexcept override;

    /// Option for the node creation.
    enum DynamicNodeOption : unsigned
    {
        /// no ports can be added dynamically. Ports are not saved persistently.
        NoDynamicPorts = 0,
        /// input ports may be added dynamically and are saved persistently.
        DynamicInput = 1 << 0,
        /// output ports may be added dynamically and are saved persistently.
        DynamicOutput = 1 << 1,
        /// both inputs and ouput ports can be added dynamically and are saved
        /// persistently.
        DynamicInputAndOutput = DynamicInput | DynamicOutput,

        /// same as `DynamicInput` but users cannot edit type-id,
        /// caption, and other properties
        NoUserEditableInput  = DynamicInput  | 1 << 2,
        /// same as `NoUserEditableInput` but for output ports.
        NoUserEditableOutput = DynamicOutput | 1 << 3,
        /// same as `NoUserEditableInput` but for input and output ports.
        NoUserEditableInputAndOutput = NoUserEditableInput |
                                       NoUserEditableOutput,
        /// same as `DynamicInput` but users cannot add or delete ports, but may
        /// edit type-id, caption, and other properties.
        /// May be combined with `NoUserEditableInput` to disable editing too
        NoUserManagedInput  = DynamicInput  | 1 << 4,
        /// Same as `NoUserManagedInput` but for output ports.
        NoUserManagedOutput = DynamicOutput | 1 << 5,
        /// Same as `NoUserManagedInput` but for input and output ports.
        NoUserManagedInputAndOutput = NoUserManagedInput |
                                      NoUserManagedOutput,
        /// Inidicates that the user is not prompted when adding input ports
        /// Only needed if ports may be managed by the user
        HideAddPortDialogForInputs = 1 << 6,
        /// Same as `HideAddPortDialogForInputs` for output ports
        HideAddPortDialogForOutputs = 1 << 7,
        /// Same as `HideAddPortDialogForInputs` for input and output ports
        HideAddPortDialog = HideAddPortDialogForInputs |
                            HideAddPortDialogForOutputs,

        DynamicInputOnly
            [[deprecated("Use `DynamicInput` instead")]]
            = DynamicInput,
        DynamicOutputOnly
            [[deprecated("Use `DynamicOutput` instead")]]
            = DynamicOutput,

        NoUserDynamicInput
            [[deprecated("Use `NoUserEditableInput`"
                         " or `NoUserManagedInput` instead")]]
            = NoUserEditableInput | NoUserManagedInput,
        NoUserDynamicOutput
            [[deprecated("Use `NoUserEditableOutput`"
                         " or `NoUserManagedOutput` instead")]]
            = NoUserEditableOutput | NoUserManagedOutput,
        NoUserDynamicInputAndOutput
            [[deprecated("Use `NoUserEditableInputAndOutput`"
                         " or `NoUserManagedInputAndOutput` instead")]]
            = NoUserEditableInputAndOutput  | NoUserManagedInputAndOutput
    };

    using Option [[deprecated("Use `DynamicNodeOption` instead")]] = DynamicNodeOption;
    using DynamicNodeOptions = UFlags<DynamicNodeOption>;

    /**
     * @brief Returns the whitelist used for dynamic input ports.
     * Static ports are not affected by the whitelist.
     * @return Whitelist for dynamic input ports.
     */
    QStringList const& inputWhitelist() const noexcept;

    /**
     * @brief Returns the whitelist used for dynamic output ports.
     * Static ports are not affected by the whitelist.
     * @return Whitelist for dynamic output ports.
     */
    QStringList const& outputWhitelist() const noexcept;

    /**
     * @brief Getter for the dynamic node options used
     * @return
     */
    DynamicNodeOptions dynamicNodeOptions() const noexcept;
    [[deprecated("Use `dynamicNodeOptions()` instead")]]
    DynamicNodeOptions dynamicNodeOption() const noexcept
    {
        return dynamicNodeOptions();
    }

    /**
     * @brief Retruns true if the port is considered dynamic (i.e. was added at
     * runtime and may be deleted programmatically)
     * @param type Port type
     * @param idx Port Index to check
     * @return Is port dynamic
     */
    bool isDynamicPort(PortType type, PortIndex idx) const;

    /**
     * @brief Retruns true if the port is considered dynamic (i.e. was added at
     * runtime and may be deleted programmatically)
     * @param portId Port id
     * @return Is port dynamic
     */
    bool isDynamicPort(PortId portId) const;

    /**
     * @brief Appends a dynamic/user input port. User ports are saved
     * persistently and may be added, modifed or removed at runtime. Ideally
     * these should only be added outside the constructor scope.
     * If dynamic input ports are disabled for this node, the port is added
     * as a static port instead. In this case prefer `addStaticInPort` instead.
     * @param port Port to append
     * @param policy Port policy
     * @return Port id
     */
    PortId addInPort(PortInfo port, PortPolicy policy = DefaultPortPolicy);

    /**
     * @brief Appends a dynamic/user output port. User ports are saved
     * persistently and may be added, modifed or removed at runtime. Ideally
     * these should only be added outside the constructor scope.
     * If dynamic output ports are disabled for this node, the port is added
     * as a static port instead. In this case prefer `addStaticOutPort` instead.
     * @param port Port to append
     * @param policy Port policy
     * @return Port id
     */
    PortId addOutPort(PortInfo port);

    /**
     * @brief Inserts a user input port at the given position.
     * If dynamic input ports are disabled for this node, the port is inserted
     * as a static port instead. In this case prefer `addStaticInPort` instead.
     * @param port Port to insert
     * @param idx Where to insert the port. The port will always be inserted
     * behind the last static port if any was registered.
     * @param policy Port policy
     * @return Port id
     */
    PortId insertInPort(PortInfo port,int idx = -1, PortPolicy policy = DefaultPortPolicy);

    /**
     * @brief Inserts a user output port at the given position.
     * If dynamic output ports are disabled for this node, the port is inserted
     * as a static port instead. In this case prefer `addStaticOutPort` instead.
     * @param port Port to insert
     * @param idx Where to insert the port. The port will always be inserted
     * behind the last static port if any was registered.
     * @param policy Port policy
     * @return Port id
     */
    PortId insertOutPort(PortInfo port, int idx = -1);
    
    using Node::removePort;

protected:

    enum PortOption : uint8_t
    {
        StaticPort = 0,
        DynamicPort,
    };

    /**
     * @brief constructor. Must initialize the model name.
     * @param modelName Model name. May not be altered later
     * @param option Option for dynamic node. May be used to allow
     * only dynamic input or output ports (default is both)
     * @param parent Parent object
     */
    DynamicNode(QString const& modelName,
                DynamicNodeOptions options = DynamicInputAndOutput,
                GtObject* parent = nullptr);

    /**
     * @brief DynamicNode
     * @param modelName
     * @param inputWhiteList
     * @param outputWhiteList
     * @param options
     * @param parent
     */
    DynamicNode(QString const& modelName,
                QStringList inputWhiteList,
                QStringList outputWhiteList,
                DynamicNodeOptions options = DynamicInputAndOutput,
                GtObject* parent = nullptr);

    /**
     * @brief Appends a static input port. Static ports are like the regular
     * ports and are not saved persistently. They should only be created within
     * the constructor scope. The port will always be inserted
     * before any dynamic port.
     * @param port Port to append
     * @param policy Port policy
     * @return Port id
     */
    PortId addStaticInPort(PortInfo port, PortPolicy policy = DefaultPortPolicy);

    /**
     * @brief Appends a static output port. Static ports are like the regular
     * ports and are not saved persistently. They should only be created within
     * the constructor scope. The port will always be inserted
     * before any dynamic port.
     * @param port Port to append
     * @return Port id
     */
    PortId addStaticOutPort(PortInfo port);

    /**
     * @brief Common helper method for inserting a port at a given location.
     * It can both insert a static and dynamic/user port.
     * @param option Port option (static or dynamic). If dynamic ports are
     * disabled for this node and port type, the port is treated as a static
     * port instead.
     * @param type Port type
     * @param port Port to insert
     * @param idx Where to insert the port
     * @return Port id
     */
    virtual PortId insertPort(PortOption option,
                              PortType type,
                              PortInfo port,
                              int idx = -1);

    /**
     * @brief Can be used to override the portId used for inserting a new port
     * @param portId PortId to verify
     * @return New Port id
     */
    virtual PortId verifyPortId(PortId portId);

private slots:

    /**
     * @brief Removes the property container entry for the removed port
     * @param type
     * @param idx
     */
    void onPortDeleted(PortType type, PortIndex idx);

    /**
     * @brief Updates the property container entry for the changed port
     * @param portId
     */
    void onPortChanged(PortId portId);

    /**
     * @brief Inserts the port described by the property container entry to
     * the node
     * @param idx
     */
    void onPortEntryAdded(int idx);

    /**
     * @brief Updates the given port
     * @param idx
     * @param property
     */
    void onPortEntryChanged(int idx, GtAbstractProperty* = nullptr);

    /**
     * @brief Removes the given port
     * @param idx
     */
    void onPortEntryRemoved(int idx);

private:

    // hide defaul add/insert/remove port method in favor of custom methods
    using Node::addInPort;
    using Node::addOutPort;
    using Node::insertInPort;
    using Node::insertOutPort;
    using Node::insertPort;

    struct Impl;
    std::unique_ptr<Impl> pimpl;

    /**
     * @brief Returns the offset for to the first index of a dynamic port.
     * @param type Port type to get offset from
     * @return Offset to beginning of the first index of a dynamic port.
     */
    int offset(PortType type) const;
    /**
     * @brief Can be used to check which port tyoe the container belongs to
     * @param container Container to get port type from
     * @return Port Type (NoType if the container does not match any member)
     */
    PortType toPortType(GtPropertyStructContainer const& container) const noexcept;

    /**
     * @brief Access the property container that belonges to the speicifed port
     * type. Will throw if an invalid port type was specified
     * @param type Port type
     * @return Property container
     */
    GtPropertyStructContainer& dynamicPorts(PortType type) noexcept(false);
    GtPropertyStructContainer const& dynamicPorts(PortType type) const noexcept(false);

    /**
     * @brief Checks if the QObject ptr matches any property container and
     * returns said container. Useful mapping the sender of a singal to a
     * property container
     * @param sender
     * @return Property container matched by obj. Null if the pointer does not
     * match any property containers
     */
    GtPropertyStructContainer* toDynamicPorts(QObject* obj) noexcept;

    /**
     * @brief Exception safe helper method for accessing the property entry
     * denoted by idx
     * @param container Container to access
     * @param idx Index to access
     * @return Pointer to entry (may be null if index does not match a valid entry)
     */
    static GtPropertyStructInstance* propertyAt(GtPropertyStructContainer* container,
                                                int idx) noexcept;
};

} // namespace intelli

#endif // GT_INTELLI_DYNAMICNODE_H

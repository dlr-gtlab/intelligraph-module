/*
 * GTlab IntelliGraph
 *
 *  SPDX-License-Identifier: BSD-3-Clause
 *  SPDX-FileCopyrightText: 2024 German Aerospace Center
 *
 *  Author: Marius Bröcker <marius.broecker@dlr.de>
 */

#include "intelli/graphbuilder.h"

#include "intelli/graph.h"
#include "intelli/connection.h"
#include "intelli/nodefactory.h"
#include "intelli/nodedatafactory.h"

#include <gt_utilities.h>

#include <exception>

#include <intelli/node/graphinputprovider.h>
#include <intelli/node/graphoutputprovider.h>

using namespace intelli;

struct GraphBuilder::Impl
{
    // cppcheck-suppress unusedStructMember
    Graph* graph{};
};

GraphBuilder::GraphBuilder(Graph& graph) :
    pimpl(std::make_unique<Impl>(Impl{&graph}))
{ }

GraphBuilder::~GraphBuilder() = default;

GraphBuilder::GraphData
GraphBuilder::addGraph(std::vector<PortInfo> const& inPorts,
                       std::vector<PortInfo> const& outPorts,
                       Position pos) noexcept(false)
{
    return addGraph(inPorts, outPorts, {}, {}, {}, pos);
}

GraphBuilder::GraphData
GraphBuilder::addGraph(std::vector<PortInfo> const& inPorts,
                       std::vector<PortInfo> const& outPorts,
                       NodeUuid const& graphUuid,
                       NodeUuid const& inNodeUuid,
                       NodeUuid const& outNodeUuid,
                       Position pos) noexcept(false)
{
    auto graph = std::make_unique<Graph>();
    if (!graphUuid.isEmpty()) graph->setUuid(graphUuid);

    graph->initInputOutputProviders();

    GraphInputProvider* input   = graph->inputProvider();
    GraphOutputProvider* output = graph->outputProvider();

    if (!input || !output)
    {
        throw std::logic_error{
            std::string{
                "GraphBuilder: Failed to intialize group input and output providers! " +
                gt::brackets(pimpl->graph->caption().toStdString())
            }
        };
    }

    // custom uuids for input and output provider
    if (!inNodeUuid.isEmpty()) input->setUuid(inNodeUuid);
    if (!outNodeUuid.isEmpty()) output->setUuid(outNodeUuid);

    if (!inNodeUuid.isEmpty() || !outNodeUuid.isEmpty()) graph->resetGlobalConnectionModel();

    auto success = true;
    for (auto& port : inPorts)
    {
        success &= graph->addInPort(std::move(port)).isValid();
    }
    for (auto& port : outPorts)
    {
        success &= graph->addOutPort(std::move(port)).isValid();
    }

    if (!success)
    {
        throw std::logic_error{
            std::string{
                "GraphBuilder: Failed to insert input or output ports! " +
                gt::brackets(pimpl->graph->caption().toStdString())
            }
        };
    }

    return {
        addNode(std::move(graph), pos),
        *input,
        *output
    };
}

Node&
GraphBuilder::addNode(QString const& className,
                      Position pos) noexcept(false)
{
    return addNode(className, NodeUuid{}, pos);
}

Node&
GraphBuilder::addNode(QString const& className,
                      NodeUuid const& nodeUuid,
                      Position pos) noexcept(false)
{
    auto node = NodeFactory::instance().tryMakeNode(className);
    if (!node)
    {
        throw std::logic_error{
            std::string{
                "Failed to create node for classname: " +
                gt::squoted(className.toStdString()) +
                " (object may not be invokable)"
            }
        };
    }

    return addNodeHelper(std::move(node), pos, nodeUuid);
}

Node&
GraphBuilder::addNodeHelper(std::unique_ptr<Node> node,
                            Position pos,
                            NodeUuid const& nodeUuid)
{
    assert(node);
    if (!pos.isNull()) node->setPos(pos);
    if (!nodeUuid.isEmpty()) node->setUuid(nodeUuid);

    auto* ptr = pimpl->graph->appendNode(std::move(node));
    if (!ptr)
    {
        throw std::logic_error{
            std::string{
                "GraphBuilder: Failed to append node! " +
                gt::brackets(pimpl->graph->caption().toStdString())
            }
        };
    }

    return *ptr;
}

ConnectionId
GraphBuilder::connect(Node& from,
                      PortIndex outIdx,
                      Node& to,
                      PortIndex inIdx) noexcept(false)
{
    auto const buildError = [&](){
        return std::string{
            "GraphBuilder: Failed to connect node " +
            gt::squoted(from.caption().toStdString()) + " and " +
            gt::squoted(to.caption().toStdString())
        };
    };
    auto const buildPortError = [&](unsigned idx, auto str){
        return buildError() +
            ", " + str + "-going port index '" + std::to_string(idx) +
            "' is out of bounds! " +
               gt::brackets(pimpl->graph->caption().toStdString());
    };

    // check if nodes exist within the graph
    if (&from != pimpl->graph->findNode(from.id()) ||
        &to   != pimpl->graph->findNode(to.id()))
    {
        Node& errNode = (&from != pimpl->graph->findNode(from.id())) ? from : to;
        throw std::logic_error{
            buildError() +
            ", node '" + errNode.caption().toStdString() +
            "' has not been added to the graph before! " +
            gt::brackets(pimpl->graph->caption().toStdString())
        };
    }

    // check if out and in going ports exists
    auto* outPort = from.port(from.portId(PortType::Out, outIdx));
    if (!outPort)
    {
        throw std::logic_error{ buildPortError(outIdx, "out") };
    }
    auto* inPort  = to.port(to.portId(PortType::In, inIdx));
    if (!inPort)
    {
        throw std::logic_error{ buildPortError(inIdx, "in") };
    }

    // check if port type ids match
    if (!NodeDataFactory::instance().canConvert(outPort->typeId, inPort->typeId))
    {
        throw std::logic_error{
            buildError() +
            ", cannot convert port types! " +
            gt::squoted(outPort->typeId.toStdString()) + " to " +
            gt::squoted(inPort->typeId.toStdString()) + " " +
            gt::brackets(pimpl->graph->caption().toStdString())
        };
    }

    ConnectionId conId{};
    conId.outNodeId = from.id();
    conId.outPort = from.portId(PortType::Out, outIdx);
    conId.inNodeId = to.id();
    conId.inPort = to.portId(PortType::In, inIdx);

    if (!pimpl->graph->appendConnection(conId))
    {
        throw std::logic_error{
            buildError() +
            ", creating connection failed! " +
            gt::brackets(pimpl->graph->caption().toStdString())
        };
    }

    return conId;
}

ConnectionId
GraphBuilder::connect(NodeId from,
                      PortIndex outIdx,
                      NodeId to,
                      PortIndex inIdx) noexcept(false)
{
    auto const buildError = [&](){
        return std::string{
            "GraphBuilder: Failed to connect node " +
            gt::squoted(std::to_string(from)) + " and " +
            gt::squoted(std::to_string(to))
        };
    };

    Node* sourceNode = pimpl->graph->findNode(from);
    Node* targetNode = pimpl->graph->findNode(to);

    // check if nodes exist within the graph
    if (!sourceNode || !targetNode)
    {
        throw std::logic_error{
            buildError() +
            ", nodes have not been added to the graph before! " +
            gt::brackets(pimpl->graph->caption().toStdString())
        };
    }

    return connect(*sourceNode, outIdx, *targetNode, inIdx);
}

void
GraphBuilder::disconnect(Node& from,
                         PortIndex outIdx,
                         Node& to,
                         PortIndex inIdx) noexcept(false)
{
    auto const buildError = [&](){
        return std::string{
            "GraphBuilder: Failed to disconnect node " +
            gt::squoted(from.caption().toStdString()) + " and " +
            gt::squoted(to.caption().toStdString())
        };
    };
    auto const buildPortError = [&](unsigned idx, auto str){
        return buildError() +
               ", " + str + "-going port index '" + std::to_string(idx) +
               "' is out of bounds! " +
               gt::brackets(pimpl->graph->caption().toStdString());
    };

    // check if nodes exist within the graph
    if (&from != pimpl->graph->findNode(from.id()) ||
        &to   != pimpl->graph->findNode(to.id()))
    {
        Node& errNode = (&from != pimpl->graph->findNode(from.id())) ? from : to;
        throw std::logic_error{
            buildError() +
            ", node '" + errNode.caption().toStdString() +
            "' has not been added to the graph before! " +
            gt::brackets(pimpl->graph->caption().toStdString())
        };
    }

    // check if out and in going ports exists
    auto* outPort = from.port(from.portId(PortType::Out, outIdx));
    if (!outPort)
    {
        throw std::logic_error{ buildPortError(outIdx, "out") };
    }
    auto* inPort  = to.port(to.portId(PortType::In, inIdx));
    if (!inPort)
    {
        throw std::logic_error{ buildPortError(inIdx, "in") };
    }

    ConnectionId conId{};
    conId.outNodeId = from.id();
    conId.outPort = from.portId(PortType::Out, outIdx);
    conId.inNodeId = to.id();
    conId.inPort = to.portId(PortType::In, inIdx);

    if (!pimpl->graph->deleteConnection(conId))
    {
        throw std::logic_error{
            buildError() +
            ", disconnecting failed! " +
            gt::brackets(pimpl->graph->caption().toStdString())
        };
    }
}

void
GraphBuilder::disconnect(NodeId from,
                         PortIndex outIdx,
                         NodeId to,
                         PortIndex inIdx) noexcept(false)
{
    auto const buildError = [&](){
        return std::string{
            "GraphBuilder: Failed to disconnect node " +
            gt::squoted(std::to_string(from)) + " and " +
            gt::squoted(std::to_string(to))
        };
    };

    Node* sourceNode = pimpl->graph->findNode(from);
    Node* targetNode = pimpl->graph->findNode(to);

    // check if nodes exist within the graph
    if (!sourceNode || !targetNode)
    {
        throw std::logic_error{
            buildError() +
            ", nodes have not been added to the graph before! " +
            gt::brackets(pimpl->graph->caption().toStdString())
        };
    }

    return disconnect(*sourceNode, outIdx, *targetNode, inIdx);
}

void
intelli::setNodeProperty(Node& node,
                         QString const& propertyId,
                         QVariant value) noexcept(false)
{
    auto* property = node.findProperty(propertyId);
    if (!property)
    {
        throw std::logic_error{
            "Failed to set node property " +
            gt::squoted(propertyId.toStdString()) +
            ", property not found!"
        };
    }

    if (!property->setValueFromVariant(value))
    {
        throw std::logic_error{
            "Failed to set node property " +
            gt::squoted(propertyId.toStdString()) +
            "!"
        };
    }
}

QVariant
intelli::nodeProperty(Node& node,
                      QString const& propertyId) noexcept(false)
{
    auto* property = node.findProperty(propertyId);
    if (!property)
    {
        throw std::logic_error{
            "Failed to get value of node property " +
            gt::squoted(propertyId.toStdString()) +
            ", property not found!"
        };
    }

    return property->valueToVariant();
}

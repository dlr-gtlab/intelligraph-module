/*
 * GTlab IntelliGraph
 *
 *  SPDX-License-Identifier: BSD-3-Clause
 *  SPDX-FileCopyrightText: 2026 German Aerospace Center
 *
 *  Author: Marius Bröcker <marius.broecker@dlr.de>
 */

#include <gtest/gtest.h>

#include <intelli/graphutilities.h>
#include <intelli/graph.h>
#include <intelli/graphbuilder.h>
#include <intelli/graphexecmodel.h>
#include <intelli/data/double.h>
#include <intelli/data/int.h>
#include <intelli/data/list.h>
#include <intelli/node/graphinputprovider.h>
#include <intelli/node/graphoutputprovider.h>

#include <gt_objectmemento.h>
#include <gt_objectmementodiff.h>

namespace intelli
{

namespace test
{

class ScalarTestGraph
{
public:

    ScalarTestGraph()
    {
        intelli::GraphBuilder builder{graph};
        intelli::Node& In1 = builder.addNode("intelli::DoubleInputNode").setCaption("In1");
        intelli::Node& In2 = builder.addNode("intelli::IntInputNode").setCaption("In2");
        intelli::Node& M1 = builder.addNode("intelli::NumberMathNode").setCaption("M1");
        intelli::Node& M2 = builder.addNode("intelli::NumberMathNode").setCaption("M2");
        intelli::Node& D1 = builder.addNode("intelli::NumberDisplayNode").setCaption("D1");
        intelli::Node& D2 = builder.addNode("intelli::NumberDisplayNode").setCaption("D2");
        intelli::Node& D3 = builder.addNode("intelli::NumberDisplayNode").setCaption("D3");

        intelli::setNodeProperty(In1, "value", 11);
        intelli::setNodeProperty(In2, "value", 20);
        setNodeProperty(M1, QStringLiteral("operation"), QStringLiteral("Plus"));
        setNodeProperty(M2, QStringLiteral("operation"), QStringLiteral("Plus"));

        builder.connect(In1, PortIndex(0), M1, PortIndex(0));
        builder.connect(In1, PortIndex(0), M1, PortIndex(1));

        builder.connect(M1,  PortIndex(0), M2, PortIndex(0));
        builder.connect(In2, PortIndex(0), M2, PortIndex(1));

        builder.connect(In1, PortIndex(0), D1, PortIndex(0));
        builder.connect(M1, PortIndex(0), D2, PortIndex(0));
        builder.connect(M2, PortIndex(0), D3, PortIndex(0));

        in1Uuid = In1.uuid();
        in1Id   = In1.id();

        in2Uuid = In2.uuid();
        in2Id   = In2.id();

        m1Uuid = M1.uuid();
        m1Id   = M1.id();

        m2Uuid = M2.uuid();
        m2Id   = M2.id();

        d1Uuid = D1.uuid();
        d1Id   = D1.id();

        d2Uuid = D2.uuid();
        d2Id   = D2.id();

        d3Uuid = D3.uuid();
        d3Id   = D3.id();
    }

    void verify() const
    {
        EXPECT_TRUE(graph.findNode(in1Id));
        EXPECT_TRUE(graph.findNode(in2Id));
        EXPECT_TRUE(graph.findNode(m1Id));
        EXPECT_TRUE(graph.findNode(m2Id));
        EXPECT_TRUE(graph.findNode(d1Id));
        EXPECT_TRUE(graph.findNode(d2Id));
        EXPECT_TRUE(graph.findNode(d3Id));

        auto const& conModel = graph.connectionModel();

        {
            auto nodesIter = conModel.iterateNodeIds(in1Id);
            QSet<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
            QSet<NodeId> expectedDependencies{d1Id, m1Id};
            EXPECT_EQ(dependencies, expectedDependencies);
        }
        {
            auto nodesIter = conModel.iterateNodeIds(in2Id);
            QSet<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
            QSet<NodeId> expectedDependencies{m2Id};
            EXPECT_EQ(dependencies, expectedDependencies);
        }
        {
            auto nodesIter = conModel.iterateNodeIds(m1Id);
            QSet<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
            QSet<NodeId> expectedDependencies{in1Id, m2Id, d2Id};
            EXPECT_EQ(dependencies, expectedDependencies);
        }
        {
            auto nodesIter = conModel.iterateNodeIds(m2Id);
            QSet<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
            QSet<NodeId> expectedDependencies{in2Id, m1Id, d3Id};
            EXPECT_EQ(dependencies, expectedDependencies);
        }
        {
            auto nodesIter = conModel.iterateNodeIds(d1Id);
            QSet<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
            QSet<NodeId> expectedDependencies{in1Id};
            EXPECT_EQ(dependencies, expectedDependencies);
        }
        {
            auto nodesIter = conModel.iterateNodeIds(d2Id);
            QSet<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
            QSet<NodeId> expectedDependencies{m1Id};
            EXPECT_EQ(dependencies, expectedDependencies);
        }
        {
            auto nodesIter = conModel.iterateNodeIds(d3Id);
            QSet<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
            QSet<NodeId> expectedDependencies{m2Id};
            EXPECT_EQ(dependencies, expectedDependencies);
        }
        EXPECT_TRUE(graph.inputProvider());
        EXPECT_TRUE(graph.outputProvider());

        EXPECT_EQ(conModel.size(), 9); // 7 + 2 providers of root graph
    }

    void verifyEvaluation()
    {
        // evaluate graph
        GraphExecutionModel model{graph};
        auto future = model.evaluateNode(d1Uuid)
                          .join(model.evaluateNode(d2Uuid))
                          .join(model.evaluateNode(d3Uuid));
        auto timeout = !future.wait(std::chrono::seconds{5});
        EXPECT_FALSE(timeout);
        if (timeout) return;
        auto d1Data = future.get(d1Uuid, PortType::In, PortIndex(0)).as<DoubleData>();
        EXPECT_DOUBLE_EQ((d1Data ? d1Data->value() : -1.0), 11);
        auto d2Data = future.get(d2Uuid, PortType::In, PortIndex(0)).as<DoubleData>();
        EXPECT_DOUBLE_EQ((d2Data ? d2Data->value() : -1.0), 22);
        auto d3Data = future.get(d3Uuid, PortType::In, PortIndex(0)).as<DoubleData>();
        EXPECT_DOUBLE_EQ((d3Data ? d3Data->value() : -1.0), 42);
    }

    intelli::Graph graph;
    intelli::NodeUuid in1Uuid, in2Uuid, m1Uuid, m2Uuid, d1Uuid, d2Uuid, d3Uuid;
    intelli::NodeId in1Id, in2Id, m1Id, m2Id, d1Id, d2Id, d3Id;
};

class ListTestGraph
{
public:

    ListTestGraph()
    {
        intelli::GraphBuilder builder{graph};
        intelli::Node& In1 = builder.addNode("intelli::DoubleInputNode").setCaption("In1");
        intelli::Node& In2 = builder.addNode("intelli::IntInputNode").setCaption("In2");
        intelli::Node& In3 = builder.addNode("intelli::DoubleInputNode").setCaption("In3");
        intelli::Node& Idx = builder.addNode("intelli::IntInputNode").setCaption("Idx");
        intelli::Node& L1 = builder.addNode("intelli::ToListNode").setCaption("L1");
        intelli::Node& L2 = builder.addNode("intelli::ListGetSizeNode").setCaption("L2");
        intelli::Node& L3 = builder.addNode("intelli::ListGetItemNode").setCaption("L3");
        intelli::Node& D1 = builder.addNode("intelli::NumberDisplayNode").setCaption("D1");
        intelli::Node& D2 = builder.addNode("intelli::NumberDisplayNode").setCaption("D2");

        intelli::setNodeProperty(In1, "value", 6);
        intelli::setNodeProperty(In2, "value", 12);
        intelli::setNodeProperty(In3, "value", 24);
        intelli::setNodeProperty(Idx, "value", 2);
        setNodeProperty(L1, QStringLiteral("typeId"), typeId<DoubleData>());
        setNodeProperty(L2, QStringLiteral("typeId"), typeId<DoubleData>());
        setNodeProperty(L3, QStringLiteral("typeId"), typeId<DoubleData>());

        intelli::DynamicNode* toListNode = qobject_cast<intelli::DynamicNode*>(&L1);
        assert(toListNode);
        toListNode->addInPort(makePort(typeId<DoubleData>()));
        toListNode->addInPort(makePort(typeId<DoubleData>()));
        assert(toListNode->getPorts(PortType::In).size() == 3u);
        assert(L1.getPorts(PortType::In).size() == 3u);

        builder.connect(In1, PortIndex(0), L1, PortIndex(0));
        builder.connect(In2, PortIndex(0), L1, PortIndex(1));
        builder.connect(In3, PortIndex(0), L1, PortIndex(2));

        builder.connect(L1, PortIndex(0), L2, PortIndex(0));

        builder.connect(L1, PortIndex(0), L3, PortIndex(0));
        builder.connect(Idx, PortIndex(0), L3, PortIndex(1));

        builder.connect(L2, PortIndex(0), D1, PortIndex(0));
        builder.connect(L3, PortIndex(0), D2, PortIndex(0));

        in1Uuid = In1.uuid();
        in1Id   = In1.id();

        in2Uuid = In2.uuid();
        in2Id   = In2.id();

        in3Uuid = In3.uuid();
        in3Id   = In3.id();

        idxUuid = Idx.uuid();
        idxId   = Idx.id();

        l1Uuid = L1.uuid();
        l1Id   = L1.id();

        l2Uuid = L2.uuid();
        l2Id   = L2.id();

        l3Uuid = L3.uuid();
        l3Id   = L3.id();

        d1Uuid = D1.uuid();
        d1Id   = D1.id();

        d2Uuid = D2.uuid();
        d2Id   = D2.id();
    }

    void verify() const
    {
        EXPECT_TRUE(graph.findNode(in1Id));
        EXPECT_TRUE(graph.findNode(in2Id));
        EXPECT_TRUE(graph.findNode(in3Id));
        EXPECT_TRUE(graph.findNode(idxId));
        EXPECT_TRUE(graph.findNode(l1Id));
        EXPECT_TRUE(graph.findNode(l2Id));
        EXPECT_TRUE(graph.findNode(l3Id));
        EXPECT_TRUE(graph.findNode(d1Id));
        EXPECT_TRUE(graph.findNode(d2Id));

        auto const& conModel = graph.connectionModel();

        {
            auto nodesIter = conModel.iterateNodeIds(in1Id);
            QSet<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
            QSet<NodeId> expectedDependencies{l1Id};
            EXPECT_EQ(dependencies, expectedDependencies);
        }
        {
            auto nodesIter = conModel.iterateNodeIds(in2Id);
            QSet<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
            QSet<NodeId> expectedDependencies{l1Id};
            EXPECT_EQ(dependencies, expectedDependencies);
        }
        {
            auto nodesIter = conModel.iterateNodeIds(in3Id);
            QSet<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
            QSet<NodeId> expectedDependencies{l1Id};
            EXPECT_EQ(dependencies, expectedDependencies);
        }
        {
            auto nodesIter = conModel.iterateNodeIds(idxId);
            QSet<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
            QSet<NodeId> expectedDependencies{l3Id};
            EXPECT_EQ(dependencies, expectedDependencies);
        }
        {
            auto nodesIter = conModel.iterateNodeIds(l1Id);
            QSet<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
            QSet<NodeId> expectedDependencies{in1Id, in2Id, in3Id, l2Id, l3Id};
            EXPECT_EQ(dependencies, expectedDependencies);
        }
        {
            auto nodesIter = conModel.iterateNodeIds(l2Id);
            QSet<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
            QSet<NodeId> expectedDependencies{l1Id, d1Id};
            EXPECT_EQ(dependencies, expectedDependencies);
        }
        {
            auto nodesIter = conModel.iterateNodeIds(l3Id);
            QSet<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
            QSet<NodeId> expectedDependencies{l1Id, idxId, d2Id};
            EXPECT_EQ(dependencies, expectedDependencies);
        }
        {
            auto nodesIter = conModel.iterateNodeIds(d1Id);
            QSet<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
            QSet<NodeId> expectedDependencies{l2Id};
            EXPECT_EQ(dependencies, expectedDependencies);
        }
        {
            auto nodesIter = conModel.iterateNodeIds(d2Id);
            QSet<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
            QSet<NodeId> expectedDependencies{l3Id};
            EXPECT_EQ(dependencies, expectedDependencies);
        }
        EXPECT_TRUE(graph.inputProvider());
        EXPECT_TRUE(graph.outputProvider());

        EXPECT_EQ(conModel.size(), 11); // 9 + 2 providers of root graph
    }

    void verifyEvaluation()
    {
        // evaluate graph
        GraphExecutionModel model{graph};
        auto future = model.evaluateNode(d1Uuid)
                          .join(model.evaluateNode(d2Uuid));
        auto timeout = !future.wait(std::chrono::seconds{5});
        EXPECT_FALSE(timeout);
        if (timeout) return;
        auto d1Data = future.get(d1Uuid, PortType::In, PortIndex(0)).as<IntData>();
        EXPECT_EQ((d1Data ? d1Data->value() : -1), 3);
        auto d2Data = future.get(d2Uuid, PortType::In, PortIndex(0)).as<DoubleData>();
        EXPECT_DOUBLE_EQ((d2Data ? d2Data->value() : -1.0), 24.0);
    }

    intelli::Graph graph;
    intelli::NodeUuid in1Uuid, in2Uuid, in3Uuid, idxUuid, l1Uuid, l2Uuid, l3Uuid, d1Uuid, d2Uuid;
    intelli::NodeId in1Id, in2Id, in3Id, idxId, l1Id, l2Id, l3Id, d1Id, d2Id;
};

class ForwardingTestGraph
{
public:

    virtual ~ForwardingTestGraph() = default;
    ForwardingTestGraph()
    {
        intelli::GraphBuilder builder{graph};
        intelli::Node& In1 = builder.addNode("intelli::DoubleInputNode").setCaption("In1");
        intelli::Node& In2 = builder.addNode("intelli::IntInputNode").setCaption("In2");
        intelli::Node& M1 = builder.addNode("intelli::NumberMathNode").setCaption("M1");
        intelli::Node& D0 = builder.addNode("intelli::NumberDisplayNode").setCaption("D0");
        intelli::Node& D1 = builder.addNode("intelli::NumberDisplayNode").setCaption("D1");
        intelli::Node& D2 = builder.addNode("intelli::NumberDisplayNode").setCaption("D2");

        intelli::setNodeProperty(In1, "value", 26);
        intelli::setNodeProperty(In2, "value", 8);
        setNodeProperty(M1, QStringLiteral("operation"), QStringLiteral("Plus"));

        auto group = builder.addGraph(
            {
                typeId<DoubleData>(), // forwards to 1. port of output
                typeId<DoubleData>(), // forwards to 2. port of output
                typeId<DoubleData>()  // forwards to 3. port of output
            }, {
                typeId<DoubleData>(), // connected to 1. port of M and D0
                typeId<DoubleData>(), // connected to 2. port of M
                typeId<DoubleData>()  // not connected to any port
            }
        );
        group.graph.setCaption(QStringLiteral("G"));
        group.inNode.setCaption(QStringLiteral("I"));
        group.outNode.setCaption(QStringLiteral("O"));

        // build group logic (forwarding graph)
        {
            GraphBuilder groupBuilder(group.graph);
            groupBuilder.connect(group.inNode, PortIndex{0}, group.outNode, PortIndex{0});
            groupBuilder.connect(group.inNode, PortIndex{1}, group.outNode, PortIndex{1});
            groupBuilder.connect(group.inNode, PortIndex{2}, group.outNode, PortIndex{2});
        }

        builder.connect(In1, PortIndex{0}, group.graph, PortIndex{0});
        builder.connect(In2, PortIndex{0}, group.graph, PortIndex{1});
        builder.connect(In2, PortIndex{0}, group.graph, PortIndex{2});

        builder.connect(group.graph, PortIndex{0}, M1, PortIndex{0});
        builder.connect(group.graph, PortIndex{1}, M1, PortIndex{1});
        builder.connect(group.graph, PortIndex{0}, D0, PortIndex{0});

        builder.connect(M1,  PortIndex{0}, D1, PortIndex{0});
        builder.connect(In2, PortIndex{0}, D2, PortIndex{0});

        in1Id   = In1.id();
        in1Uuid = In1.uuid();

        in2Id   = In2.id();
        in2Uuid = In2.uuid();

        gId    = group.graph.id();
        gUuid  = group.graph.uuid();

        m1Id   = M1.id();
        m1Uuid = M1.uuid();

        d0Id   = D0.id();
        d0Uuid = D0.uuid();

        d1Id   = D1.id();
        d1Uuid = D1.uuid();

        d2Id   = D2.id();
        d2Uuid = D2.uuid();
    }

    void verify() const
    {
        EXPECT_TRUE(graph.findNode(in1Id));
        EXPECT_TRUE(graph.findNode(in2Id));
        EXPECT_TRUE(graph.findNode(gId));
        EXPECT_TRUE(graph.findNode(m1Id));
        EXPECT_TRUE(graph.findNode(d0Id));
        EXPECT_TRUE(graph.findNode(d1Id));
        EXPECT_TRUE(graph.findNode(d2Id));

        auto const* subgraph = qobject_cast<Graph const*>(graph.findNode(gId));
        ASSERT_TRUE(subgraph);

        auto const& conModel = graph.connectionModel();
        auto const* subConModel = &subgraph->connectionModel();
        EXPECT_EQ(subConModel->size(), 2);

        EXPECT_EQ(subgraph->parentGraph(), &graph);
        EXPECT_TRUE(graph.isRootGraph());
        EXPECT_FALSE(subgraph->isRootGraph());

        auto inPorts = subgraph->getPorts(PortType::In);
        auto outPorts = subgraph->getPorts(PortType::Out);

        ASSERT_EQ(inPorts.size(), 3u);
        ASSERT_EQ(outPorts.size(), 3u);

        EXPECT_EQ(inPorts[0].typeId, typeId<DoubleData>());
        EXPECT_EQ(inPorts[1].typeId, typeId<DoubleData>());
        EXPECT_EQ(inPorts[2].typeId, typeId<DoubleData>());
        EXPECT_EQ(outPorts[0].typeId, typeId<DoubleData>());
        EXPECT_EQ(outPorts[1].typeId, typeId<DoubleData>());
        EXPECT_EQ(outPorts[2].typeId, typeId<DoubleData>());

        {
            auto nodesIter = conModel.iterateNodeIds(in1Id);
            QSet<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
            QSet<NodeId> expectedDependencies{gId};
            EXPECT_EQ(dependencies, expectedDependencies);
        }

        {
            auto nodesIter = conModel.iterateNodeIds(in2Id);
            QSet<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
            QSet<NodeId> expectedDependencies{gId, d2Id};
            EXPECT_EQ(dependencies, expectedDependencies);
        }

        {
            auto nodesIter = conModel.iterateNodeIds(m1Id);
            QSet<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
            QSet<NodeId> expectedDependencies{gId, d1Id};
            EXPECT_EQ(dependencies, expectedDependencies);
        }

        {
            auto nodesIter = conModel.iterateNodeIds(gId);
            QSet<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
            QSet<NodeId> expectedDependencies{in1Id, in2Id, m1Id, d0Id};
            EXPECT_EQ(dependencies, expectedDependencies);
        }

        EXPECT_TRUE(graph.inputProvider());
        EXPECT_TRUE(graph.outputProvider());

        EXPECT_EQ(conModel.size(), 9);
    }

    void verifyEvaluation()
    {
        // evaluate graph
        GraphExecutionModel model{graph};
        auto future = model.evaluateNode(d0Uuid)
                          .join(model.evaluateNode(d1Uuid))
                          .join(model.evaluateNode(d2Uuid));

        auto timeout = !future.wait(std::chrono::seconds{5});
        EXPECT_FALSE(timeout);
        if (timeout) return;

        auto data0 = future.get(d0Uuid, PortType::In, PortIndex(0)).as<DoubleData>();
        EXPECT_DOUBLE_EQ((data0 ? data0->value() : -1.0), 26.0);
        auto data1 = future.get(d1Uuid, PortType::In, PortIndex(0)).as<DoubleData>();
        EXPECT_DOUBLE_EQ((data1 ? data1->value() : -1.0), 34.0);
        auto data2 = future.get(d2Uuid, PortType::In, PortIndex(0)).as<IntData>(); // not converted by providers
        EXPECT_DOUBLE_EQ((data2 ? data2->value() : -1.0), 8.0);
    }

    intelli::Graph graph;
    intelli::NodeUuid in1Uuid, in2Uuid, gUuid, m1Uuid, d0Uuid, d1Uuid, d2Uuid;
    intelli::NodeId in1Id, in2Id, gId, m1Id, d0Id, d1Id, d2Id;
};

class EmptyTestGraph : public ForwardingTestGraph
{
public:

    EmptyTestGraph() : ForwardingTestGraph()
    {
        Graph* subgraph = qobject_cast<Graph*>(graph.findNode(gId));
        assert(subgraph);
        GraphInputProvider* input  = subgraph->inputProvider();
        assert(input);
        GraphOutputProvider* output = subgraph->outputProvider();
        assert(output);

        // remove group logic (empty graph)
        {
            GraphBuilder groupBuilder(*subgraph);
            groupBuilder.disconnect(input->id(), PortIndex{0}, output->id(), PortIndex{0});
            groupBuilder.disconnect(input->id(), PortIndex{1}, output->id(), PortIndex{1});
            groupBuilder.disconnect(input->id(), PortIndex{2}, output->id(), PortIndex{2});
        }
    }

    using ForwardingTestGraph::verify;

    void verifyEvaluation()
    {
        // evaluate graph
        GraphExecutionModel model{graph};
        auto future = model.evaluateNode(d0Uuid)
                          .join(model.evaluateNode(d1Uuid))
                          .join(model.evaluateNode(d2Uuid));

        auto timeout = !future.wait(std::chrono::seconds{5});
        EXPECT_FALSE(timeout);
        if (timeout) return;

        auto data0 = future.get(d0Uuid, PortType::In, PortIndex(0)).as<DoubleData>();
        EXPECT_FALSE(data0);
        auto data1 = future.get(d1Uuid, PortType::In, PortIndex(0)).as<DoubleData>();
        EXPECT_DOUBLE_EQ((data1 ? data1->value() : -1.0), 0.0);
        auto data2 = future.get(d2Uuid, PortType::In, PortIndex(0)).as<IntData>(); // not converted by providers
        EXPECT_EQ((data2 ? data2->value() : -1), 8);
    }
};

} // namespace test

} // namespace intelli


TEST(GraphUtilities, group_and_expand_objects_with_scalar_type_ids_only)
{
    using namespace intelli;

    test::ScalarTestGraph s;

    s.verify();
    s.verifyEvaluation();

    // group
    Graph* subgraph = utils::groupObjects(s.graph, "Subgraph", {s.m1Uuid, s.m2Uuid});
    ASSERT_TRUE(subgraph);

    EXPECT_EQ(subgraph->parentGraph(), &s.graph);
    EXPECT_TRUE(s.graph.isRootGraph());
    EXPECT_FALSE(subgraph->isRootGraph());

    auto inPorts = subgraph->getPorts(PortType::In);
    auto outPorts = subgraph->getPorts(PortType::Out);

    ASSERT_EQ(inPorts.size(), 2u);
    ASSERT_EQ(outPorts.size(), 2u);

    EXPECT_EQ(inPorts[0].typeId, typeId<DoubleData>());
    EXPECT_EQ(inPorts[1].typeId, typeId<DoubleData>());
    EXPECT_EQ(outPorts[0].typeId, typeId<DoubleData>());
    EXPECT_EQ(outPorts[1].typeId, typeId<DoubleData>());

    auto& conModel = s.graph.connectionModel();
    auto* subConModel = &subgraph->connectionModel();

    NodeId subgraphId = subgraph->id();
    ASSERT_EQ(conModel.node(subgraphId), subgraph);

    EXPECT_EQ(subConModel->size(), 4);

    // check subgraph inputs
    {
        auto nodesIter = conModel.iterateNodeIds(subgraph->id(), PortType::In);
        QVector<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
        QVector<NodeId> expectedDependencies{s.in1Id, s.in2Id};
        EXPECT_EQ(dependencies, expectedDependencies);
    }

    // check subgraph outputs
    {
        auto nodesIter = conModel.iterateNodeIds(subgraph->id(), PortType::Out);
        QVector<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
        QVector<NodeId> expectedDependencies{s.d2Id, s.d3Id};
        EXPECT_EQ(dependencies, expectedDependencies);
    }

    // ids may not necessarily be same, here they should
    EXPECT_EQ(subgraph->findNode(s.m1Id), s.graph.findNodeByUuid(s.m1Uuid));
    EXPECT_EQ(subgraph->findNode(s.m2Id), s.graph.findNodeByUuid(s.m2Uuid));

    // check input provider
    {
        auto nodesIter = subConModel->iterateNodeIds(subgraph->inputProvider()->id());
        QVector<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
        QVector<NodeId> expectedDependencies{s.m1Id, s.m1Id, s.m2Id};
        EXPECT_EQ(dependencies, expectedDependencies);
    }

    // check output provider
    {
        auto nodesIter = subConModel->iterateNodeIds(subgraph->outputProvider()->id());
        QVector<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
        QVector<NodeId> expectedDependencies{s.m1Id, s.m2Id};
        EXPECT_EQ(dependencies, expectedDependencies);
    }

    // check nodes in subgraph
    {
        auto nodesIter = subConModel->iterateNodeIds(s.m1Id, PortType::Out);
        QVector<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
        QVector<NodeId> expectedDependencies{s.m2Id, subgraph->outputProvider()->id()};
        EXPECT_EQ(dependencies, expectedDependencies);
    }

    s.verifyEvaluation();

    // ungroup
    std::unique_ptr<Graph> subgraphPtr{subgraph};
    subgraph = nullptr;
    subConModel = nullptr;
    bool success = utils::expandSubgraph(std::move(subgraphPtr));
    ASSERT_TRUE(success);

    ASSERT_FALSE(conModel.node(subgraphId));

    s.verify();
    s.verifyEvaluation();
}

TEST(GraphUtilities, group_and_expand_objects_with_list_types)
{
    using namespace intelli;

    test::ListTestGraph s;

    s.verify();
    s.verifyEvaluation();

    // group
    Graph* subgraph = utils::groupObjects(s.graph, "Subgraph", {s.l2Uuid, s.l3Uuid});
    ASSERT_TRUE(subgraph);

    EXPECT_EQ(subgraph->parentGraph(), &s.graph);
    EXPECT_TRUE(s.graph.isRootGraph());
    EXPECT_FALSE(subgraph->isRootGraph());

    auto inPorts = subgraph->getPorts(PortType::In);
    auto outPorts = subgraph->getPorts(PortType::Out);

    ASSERT_EQ(inPorts.size(), 2u);
    ASSERT_EQ(outPorts.size(), 2u);

    EXPECT_EQ(inPorts[0].typeId, listTypeId<DoubleData>());
    EXPECT_EQ(inPorts[1].typeId, typeId<IntData>());
    EXPECT_EQ(outPorts[0].typeId, typeId<DoubleData>());
    EXPECT_EQ(outPorts[1].typeId, typeId<DoubleData>());

    auto& conModel = s.graph.connectionModel();
    auto* subConModel = &subgraph->connectionModel();

    NodeId subgraphId = subgraph->id();
    ASSERT_EQ(conModel.node(subgraphId), subgraph);
    EXPECT_EQ(subConModel->size(), 4);

    // check subgraph inputs
    {
        auto nodesIter = conModel.iterateNodeIds(subgraph->id(), PortType::In);
        QVector<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
        QVector<NodeId> expectedDependencies{s.l1Id, s.idxId};
        EXPECT_EQ(dependencies, expectedDependencies);
    }

    // check subgraph outputs
    {
        auto nodesIter = conModel.iterateNodeIds(subgraph->id(), PortType::Out);
        QVector<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
        QVector<NodeId> expectedDependencies{s.d1Id, s.d2Id};
        EXPECT_EQ(dependencies, expectedDependencies);
    }

    // ids may not necessarily be same, here they should
    EXPECT_EQ(subgraph->findNode(s.l2Id), s.graph.findNodeByUuid(s.l2Uuid));
    EXPECT_EQ(subgraph->findNode(s.l3Id), s.graph.findNodeByUuid(s.l3Uuid));

    // check input provider
    {
        auto nodesIter = subConModel->iterateNodeIds(subgraph->inputProvider()->id());
        QVector<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
        QVector<NodeId> expectedDependencies{s.l2Id, s.l3Id, s.l3Id};
        EXPECT_EQ(dependencies, expectedDependencies);
    }

    // check output provider
    {
        auto nodesIter = subConModel->iterateNodeIds(subgraph->outputProvider()->id());
        QVector<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
        QVector<NodeId> expectedDependencies{s.l2Id, s.l3Id};
        EXPECT_EQ(dependencies, expectedDependencies);
    }

    debug(s.graph);

    s.verifyEvaluation();

    // ungroup
    std::unique_ptr<Graph> subgraphPtr{subgraph};
    subgraph = nullptr;
    subConModel = nullptr;
    bool success = utils::expandSubgraph(std::move(subgraphPtr));
    ASSERT_TRUE(success);
    ASSERT_FALSE(conModel.node(subgraphId));

    s.verify();
    s.verifyEvaluation();
}

TEST(GraphUtilities, expand_forwarding_group)
{
    using namespace intelli;

    test::ForwardingTestGraph s;

    s.verify();
    s.verifyEvaluation();

    // group
    Graph* subgraph = qobject_cast<Graph*>(s.graph.findNode(s.gId));
    ASSERT_TRUE(subgraph);

    auto& conModel = s.graph.connectionModel();

    // ungroup
    std::unique_ptr<Graph> subgraphPtr{subgraph};
    subgraph = nullptr;
    bool success = utils::expandSubgraph(std::move(subgraphPtr));
    ASSERT_TRUE(success);
    ASSERT_FALSE(conModel.node(s.gId));

    {
        auto nodesIter = conModel.iterateNodeIds(s.in1Id);
        QSet<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
        QSet<NodeId> expectedDependencies{s.m1Id, s.d0Id};
        EXPECT_EQ(dependencies, expectedDependencies);
    }

    {
        auto nodesIter = conModel.iterateNodeIds(s.in2Id);
        QSet<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
        QSet<NodeId> expectedDependencies{s.m1Id, s.d2Id};
        EXPECT_EQ(dependencies, expectedDependencies);
    }

    {
        auto nodesIter = conModel.iterateNodeIds(s.m1Id);
        QSet<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
        QSet<NodeId> expectedDependencies{s.in1Id, s.in2Id, s.d1Id};
        EXPECT_EQ(dependencies, expectedDependencies);
    }

    {
        auto nodesIter = conModel.iterateNodeIds(s.d2Id);
        QSet<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
        QSet<NodeId> expectedDependencies{s.in2Id};
        EXPECT_EQ(dependencies, expectedDependencies);
    }

    s.verifyEvaluation();
}

TEST(GraphUtilities, expand_empty_group)
{
    using namespace intelli;

    test::EmptyTestGraph s;

    s.verify();
    s.verifyEvaluation();

    // group
    Graph* subgraph = qobject_cast<Graph*>(s.graph.findNode(s.gId));
    ASSERT_TRUE(subgraph);

    auto& conModel = s.graph.connectionModel();

    // ungroup
    std::unique_ptr<Graph> subgraphPtr{subgraph};
    subgraph = nullptr;
    bool success = utils::expandSubgraph(std::move(subgraphPtr));
    ASSERT_TRUE(success);
    ASSERT_FALSE(conModel.node(s.gId));

    {
        auto nodesIter = conModel.iterateNodeIds(s.in1Id);
        QVector<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
        QVector<NodeId> expectedDependencies{};
        EXPECT_EQ(dependencies, expectedDependencies);
    }

    {
        auto nodesIter = conModel.iterateNodeIds(s.in2Id);
        QVector<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
        QVector<NodeId> expectedDependencies{s.d2Id};
        EXPECT_EQ(dependencies, expectedDependencies);
    }

    {
        auto nodesIter = conModel.iterateNodeIds(s.m1Id);
        QVector<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
        QVector<NodeId> expectedDependencies{s.d1Id};
        EXPECT_EQ(dependencies, expectedDependencies);
    }

    {
        auto nodesIter = conModel.iterateNodeIds(s.d0Id);
        QVector<NodeId> dependencies{nodesIter.begin(), nodesIter.end()};
        QVector<NodeId> expectedDependencies{};
        EXPECT_EQ(dependencies, expectedDependencies);
    }

    s.verifyEvaluation();
}

TEST(GraphUtilities, group_objects_diff_and_restore)
{
    using namespace intelli;

    test::ListTestGraph s;

    // evaluate graph
    qDebug() << "### START";

    s.verify();
    s.verifyEvaluation();

    GtObjectMemento start = s.graph.toMemento();

    qDebug() << "### GROUPING OBJECTS";
    ASSERT_TRUE(utils::groupObjects(s.graph, "Subgraph", {s.l2Uuid, s.l3Uuid}));

    s.verifyEvaluation();

    GtObjectMemento end = s.graph.toMemento();
    GtObjectMementoDiff diff{start, end};

    qDebug() << "### REVERTING DIFF";
    ASSERT_TRUE(s.graph.revertDiff(diff));
    qDebug() << "### DIFF REVERTED";

    s.verify();
    s.verifyEvaluation();

    qDebug() << "### APPLYING DIFF";
    s.graph.applyDiff(diff);
    qDebug() << "### DIFF APPLIED";

    s.verifyEvaluation();

    qDebug() << "### END";
}

/*
 * GTlab IntelliGraph
 *
 *  SPDX-License-Identifier: BSD-3-Clause
 *  SPDX-FileCopyrightText: 2026 German Aerospace Center
 *
 *  Author: Marius Bröcker <marius.broecker@dlr.de>
 */

#include "test_helper.h"

#include "node/test_dynamic.h"
#include "intelli/nodedatafactory.h"
#include "intelli/utilities.h"
#include "intelli/data/int.h"
#include "intelli/data/double.h"
#include "intelli/data/file.h"
#include "intelli/node/graphinputprovider.h"

TEST(Utilities, synchronize_new_ports)
{
    TestDynamicNode node;
    intelli::GraphInputProvider target;

    ASSERT_EQ(node.getPorts(intelli::PortType::In).size(), 0);
    ASSERT_EQ(target.getPorts(intelli::PortType::Out).size(), 0);

    intelli::utils::synchronizeNewPorts(node, target);

    // add port
    intelli::PortId portId
        = node.addInPort(intelli::makePort(intelli::typeId<intelli::IntData>())
                             .setCaption("test")
                             .setOptional(false)
                             .setToolTip("tooltip"));
    // verify source port
    {
        auto ports = node.getPorts(intelli::PortType::In);
        ASSERT_EQ(ports.size(), 1);
        EXPECT_EQ(ports[0].id(),     portId);
        EXPECT_EQ(ports[0].typeId,   intelli::typeId<intelli::IntData>());
        EXPECT_EQ(ports[0].caption,  "test");
        EXPECT_EQ(ports[0].optional, false);
        EXPECT_EQ(ports[0].toolTip,  "tooltip");
    }
    // verify target port
    {
        auto ports = target.getPorts(intelli::PortType::Out);
        ASSERT_EQ(ports.size(), 1);
        EXPECT_EQ(ports[0].id(),     portId);
        EXPECT_EQ(ports[0].typeId,   intelli::typeId<intelli::IntData>());
        EXPECT_EQ(ports[0].caption,  "test");
        EXPECT_EQ(ports[0].optional, false);
        EXPECT_EQ(ports[0].toolTip,  "tooltip");
    }

    // change port
    (*node.port(portId))
        .setCaption("changed")
        .setOptional(true)
        .setTypeId(intelli::typeId<intelli::DoubleData>());
    {
        auto ports = target.getPorts(intelli::PortType::Out);
        ASSERT_EQ(ports.size(), 1);
        EXPECT_EQ(ports[0].id(),     portId);
        EXPECT_EQ(ports[0].typeId,   intelli::typeId<intelli::IntData>());
        EXPECT_EQ(ports[0].caption,  "test");
        EXPECT_EQ(ports[0].optional, false);
        EXPECT_EQ(ports[0].toolTip,  "tooltip");
    }
    // only updated once signal is emitted
    emit node.portChanged(portId);
    {
        auto ports = target.getPorts(intelli::PortType::Out);
        ASSERT_EQ(ports.size(), 1);
        EXPECT_EQ(ports[0].id(),     portId);
        EXPECT_EQ(ports[0].typeId,   intelli::typeId<intelli::DoubleData>());
        EXPECT_EQ(ports[0].caption,  "changed");
        EXPECT_EQ(ports[0].optional, true);
        EXPECT_EQ(ports[0].toolTip,  "tooltip");
    }

    // remove port
    node.removePort(portId);
    ASSERT_EQ(node.getPorts(intelli::PortType::In).size(), 0);
    ASSERT_EQ(target.getPorts(intelli::PortType::Out).size(), 0);
}

TEST(Utilities, synchronize_new_ports_custom_functor)
{
    TestDynamicNode node;
    intelli::GraphInputProvider target;

    ASSERT_EQ(node.getPorts(intelli::PortType::In).size(), 0);
    ASSERT_EQ(target.getPorts(intelli::PortType::Out).size(), 0);

    // functor that turns port into list variant
    intelli::utils::synchronizeNewPorts(node, target, [](intelli::NodePort p){
        p.typeId = intelli::NodeDataFactory::instance().listType(p.typeId);
        return p;
    });

    // add port
    intelli::PortId portId
        = node.addInPort(intelli::makePort(intelli::typeId<intelli::IntData>()));

    // verify source port
    {
        auto ports = node.getPorts(intelli::PortType::In);
        ASSERT_EQ(ports.size(), 1);
        EXPECT_EQ(ports[0].id(),   portId);
        EXPECT_EQ(ports[0].typeId, intelli::typeId<intelli::IntData>());
    }
    // verify target port
    {
        auto ports = target.getPorts(intelli::PortType::Out);
        ASSERT_EQ(ports.size(), 1);
        EXPECT_EQ(ports[0].id(),   portId);
        EXPECT_EQ(ports[0].typeId, intelli::listTypeId<intelli::IntData>());
    }

    // change port
    node.port(portId)->setTypeId(intelli::typeId<intelli::DoubleData>());
    {
        auto ports = target.getPorts(intelli::PortType::Out);
        ASSERT_EQ(ports.size(), 1);
        EXPECT_EQ(ports[0].id(),   portId);
        EXPECT_EQ(ports[0].typeId, intelli::listTypeId<intelli::IntData>());
    }
    // only updated once signal is emitted
    emit node.portChanged(portId);
    {
        auto ports = target.getPorts(intelli::PortType::Out);
        ASSERT_EQ(ports.size(), 1);
        EXPECT_EQ(ports[0].id(),   portId);
        EXPECT_EQ(ports[0].typeId, intelli::listTypeId<intelli::DoubleData>());
    }

    // remove port
    node.removePort(portId);
    ASSERT_EQ(node.getPorts(intelli::PortType::In).size(), 0);
    ASSERT_EQ(target.getPorts(intelli::PortType::Out).size(), 0);
}

TEST(Utilities, synchronize_new_ports_existing_port)
{
    TestDynamicNode node;
    intelli::GraphInputProvider target;

    intelli::PortId exstPortId
        = node.addInPort(intelli::makePort(intelli::typeId<intelli::DoubleData>()));

    ASSERT_EQ(node.getPorts(intelli::PortType::In).size(), 1);
    ASSERT_EQ(node.port(exstPortId)->typeId, intelli::typeId<intelli::DoubleData>());
    ASSERT_EQ(target.getPorts(intelli::PortType::Out).size(), 0);

    // functor that turns port into list variant
    intelli::utils::synchronizeNewPorts(node, target, [](intelli::NodePort p){
        p.typeId = intelli::NodeDataFactory::instance().listType(p.typeId);
        return p;
    });

    // add port
    intelli::PortId addedPortId
        = node.addInPort(intelli::makePort(intelli::typeId<intelli::IntData>()));
    ASSERT_EQ(node.port(exstPortId)->typeId, intelli::typeId<intelli::DoubleData>());
    ASSERT_EQ(node.port(addedPortId)->typeId, intelli::typeId<intelli::IntData>());

    // verify source port
    {
        auto ports = node.getPorts(intelli::PortType::In);
        ASSERT_EQ(ports.size(), 2);
        EXPECT_EQ(ports[0].id(),   exstPortId);
        EXPECT_EQ(ports[0].typeId, intelli::typeId<intelli::DoubleData>());
        EXPECT_EQ(ports[1].id(),   addedPortId);
        EXPECT_EQ(ports[1].typeId, intelli::typeId<intelli::IntData>());
    }
    // verify target port
    {
        auto ports = target.getPorts(intelli::PortType::Out);
        ASSERT_EQ(ports.size(), 1);
        EXPECT_EQ(ports[0].id(),   addedPortId);
        EXPECT_EQ(ports[0].typeId, intelli::listTypeId<intelli::IntData>());
    }

    // change port
    node.port(addedPortId)->setTypeId(intelli::typeId<intelli::FileData>());
    ASSERT_EQ(node.port(exstPortId)->typeId, intelli::typeId<intelli::DoubleData>());
    ASSERT_EQ(node.port(addedPortId)->typeId, intelli::typeId<intelli::FileData>());
    {
        auto ports = target.getPorts(intelli::PortType::Out);
        ASSERT_EQ(ports.size(), 1);
        EXPECT_EQ(ports[0].id(),   addedPortId);
        EXPECT_EQ(ports[0].typeId, intelli::listTypeId<intelli::IntData>());
    }
    // only updated once signal is emitted
    emit node.portChanged(addedPortId);
    {
        auto ports = target.getPorts(intelli::PortType::Out);
        ASSERT_EQ(ports.size(), 1);
        EXPECT_EQ(ports[0].id(),   addedPortId);
        EXPECT_EQ(ports[0].typeId, intelli::listTypeId<intelli::FileData>());
    }

    // remove port
    node.removePort(addedPortId);
    ASSERT_EQ(node.getPorts(intelli::PortType::In).size(), 1);
    ASSERT_EQ(node.port(exstPortId)->typeId, intelli::typeId<intelli::DoubleData>());
    ASSERT_EQ(target.getPorts(intelli::PortType::Out).size(), 0);
}

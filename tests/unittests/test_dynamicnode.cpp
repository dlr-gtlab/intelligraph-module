/*
 * GTlab IntelliGraph
 *
 *  SPDX-License-Identifier: BSD-3-Clause
 *  SPDX-FileCopyrightText: 2024 German Aerospace Center
 * 
 *  Author: Marius Bröcker <marius.broecker@dlr.de>
 */

#include <intelli/data/bool.h>
#include <intelli/data/double.h>
#include <intelli/data/int.h>
#include <intelli/data/string.h>
#include <intelli/nodedatafactory.h>

#include "test_helper.h"
#include "node/test_dynamic.h"

#include <gt_objectmemento.h>
#include <gt_objectmementodiff.h>
#include <gt_objectfactory.h>
#include <gt_propertystructcontainer.h>
#include <gt_structproperty.h>

namespace
{

QStringList getAllTypeIds()
{
    auto typeIds = intelli::NodeDataFactory::instance().registeredTypeIds();
    std::sort(typeIds.begin(), typeIds.end());
    return typeIds;
}

QString const S_IN_CONTAINER = QStringLiteral("dynamicInPorts");
QString const S_OUT_CONTAINER = QStringLiteral("dynamicOutPorts");

QString const S_PORT_TYPE = QStringLiteral("TypeId");
QString const S_PORT_CAPTION = QStringLiteral("Caption");
QString const S_PORT_CAPTION_VISIBLE = QStringLiteral("CaptionVisible");
QString const S_PORT_OPTIONAL = QStringLiteral("Optional");
QString const S_PORT_ID = QStringLiteral("PortId");

int
containerSize(GtPropertyStructContainer* container)
{
    return container ? static_cast<int>(container->size()) : -1;
}

GtPropertyStructInstance*
containerEntry(GtPropertyStructContainer* container, int idx)
{
    if (!container || idx < 0 || static_cast<size_t>(idx) >= container->size())
    {
        return nullptr;
    }
    return &container->at(static_cast<size_t>(idx));
}

intelli::PortId
entryPortId(GtPropertyStructInstance& entry)
{
    return intelli::PortId::fromValue(entry.getMemberVal<unsigned>(S_PORT_ID));
}

} // namespace

TEST(DynamicNode, static_ports)
{
    TestDynamicWhiteListNode n{intelli::DynamicNode::DynamicInputAndOutput};

    intelli::PortId a = n.addStaticInPort(intelli::typeId<intelli::DoubleData>());
    intelli::PortId b = n.addInPort(intelli::typeId<intelli::BoolData>());
    intelli::PortId c = n.addStaticInPort(intelli::typeId<intelli::IntData>());
    intelli::PortId d = n.addInPort(intelli::typeId<intelli::StringData>());
    intelli::PortId e = n.addStaticInPort(intelli::typeId<intelli::IntData>());

    ASSERT_EQ(n.getPorts(intelli::PortType::In).size(), 5);
    EXPECT_TRUE(a.isValid());
    EXPECT_TRUE(b.isValid());
    EXPECT_TRUE(c.isValid());
    EXPECT_TRUE(d.isValid());
    EXPECT_TRUE(e.isValid());
    EXPECT_EQ(n.port(a)->typeId, intelli::typeId<intelli::DoubleData>());
    EXPECT_EQ(n.port(b)->typeId, intelli::typeId<intelli::BoolData>());
    EXPECT_EQ(n.port(c)->typeId, intelli::typeId<intelli::IntData>());
    EXPECT_EQ(n.port(d)->typeId, intelli::typeId<intelli::StringData>());
    EXPECT_EQ(n.port(e)->typeId, intelli::typeId<intelli::IntData>());
    EXPECT_EQ(n.portIndex(a).idx, 0);
    EXPECT_EQ(n.portIndex(c).idx, 1);
    EXPECT_EQ(n.portIndex(e).idx, 2);
    EXPECT_EQ(n.portIndex(b).idx, 3); // static ports are grouped together
    EXPECT_EQ(n.portIndex(d).idx, 4);

    EXPECT_FALSE(n.isDynamicPort(a));
    EXPECT_FALSE(n.isDynamicPort(c));
    EXPECT_FALSE(n.isDynamicPort(e));
    EXPECT_TRUE(n.isDynamicPort(b));
    EXPECT_TRUE(n.isDynamicPort(d));

    n.removePort(c);
    ASSERT_EQ(n.getPorts(intelli::PortType::In).size(), 4);
    EXPECT_EQ(n.portIndex(a).idx, 0);
    EXPECT_FALSE(n.portIndex(c));
    EXPECT_EQ(n.portIndex(e).idx, 1);
    EXPECT_EQ(n.portIndex(b).idx, 2);
    EXPECT_EQ(n.portIndex(d).idx, 3);

    n.removePort(b);
    ASSERT_EQ(n.getPorts(intelli::PortType::In).size(), 3);
    EXPECT_EQ(n.portIndex(a).idx, 0);
    EXPECT_FALSE(n.portIndex(c));
    EXPECT_EQ(n.portIndex(e).idx, 1);
    EXPECT_FALSE(n.portIndex(b));
    EXPECT_EQ(n.portIndex(d).idx, 2);
}

TEST(DynamicNode, no_white_list)
{
    TestDynamicWhiteListNode n{intelli::DynamicNode::DynamicInputAndOutput};

    EXPECT_EQ(n.inputWhitelist(), ::getAllTypeIds());
    EXPECT_EQ(n.outputWhitelist(), ::getAllTypeIds());

    intelli::PortId a = n.addInPort(intelli::typeId<intelli::DoubleData>());
    intelli::PortId b = n.addInPort(intelli::typeId<intelli::BoolData>());
    intelli::PortId c = n.addOutPort(intelli::typeId<intelli::DoubleData>());
    intelli::PortId d = n.addOutPort(intelli::typeId<intelli::BoolData>());
    intelli::PortId s1 = n.addStaticInPort(intelli::typeId<intelli::StringData>());
    intelli::PortId s2 = n.addStaticOutPort(intelli::typeId<intelli::StringData>());

    ASSERT_EQ(n.getPorts(intelli::PortType::In).size(), 3);
    EXPECT_TRUE(a.isValid());
    EXPECT_TRUE(b.isValid());
    EXPECT_EQ(n.port(a)->typeId, intelli::typeId<intelli::DoubleData>());
    EXPECT_EQ(n.port(b)->typeId, intelli::typeId<intelli::BoolData>());

    ASSERT_EQ(n.getPorts(intelli::PortType::Out).size(), 3);
    EXPECT_TRUE(c.isValid());
    EXPECT_TRUE(d.isValid());
    EXPECT_EQ(n.port(c)->typeId, intelli::typeId<intelli::DoubleData>());
    EXPECT_EQ(n.port(d)->typeId, intelli::typeId<intelli::BoolData>());

    // static ports bypass whitelists
    EXPECT_TRUE(s1.isValid());
    EXPECT_TRUE(s2.isValid());
    EXPECT_EQ(n.port(s1)->typeId, intelli::typeId<intelli::StringData>());
    EXPECT_EQ(n.port(s2)->typeId, intelli::typeId<intelli::StringData>());
}

TEST(DynamicNode, white_list_input_only)
{
    QStringList inputWhiteList = { intelli::typeId<intelli::DoubleData>() };
    TestDynamicWhiteListNode n{
        intelli::DynamicNode::DynamicInputAndOutput, inputWhiteList
    };

    EXPECT_EQ(n.inputWhitelist(), inputWhiteList);
    EXPECT_EQ(n.outputWhitelist(), ::getAllTypeIds());

    intelli::PortId a = n.addInPort(intelli::typeId<intelli::DoubleData>());
    intelli::PortId b = n.addInPort(intelli::typeId<intelli::BoolData>());
    intelli::PortId c = n.addOutPort(intelli::typeId<intelli::DoubleData>());
    intelli::PortId d = n.addOutPort(intelli::typeId<intelli::BoolData>());
    intelli::PortId s1 = n.addStaticInPort(intelli::typeId<intelli::StringData>());
    intelli::PortId s2 = n.addStaticOutPort(intelli::typeId<intelli::StringData>());

    // adding is allowed, but invalid typeId is converted into valid typeId
    ASSERT_EQ(n.getPorts(intelli::PortType::In).size(), 3);
    EXPECT_TRUE(a.isValid());
    EXPECT_TRUE(b.isValid());
    EXPECT_EQ(n.port(a)->typeId, intelli::typeId<intelli::DoubleData>());
    EXPECT_EQ(n.port(b)->typeId, intelli::typeId<intelli::DoubleData>());

    ASSERT_EQ(n.ports(intelli::PortType::Out).size(), 3);
    EXPECT_TRUE(c.isValid());
    EXPECT_TRUE(d.isValid());
    EXPECT_EQ(n.port(c)->typeId, intelli::typeId<intelli::DoubleData>());
    EXPECT_EQ(n.port(d)->typeId, intelli::typeId<intelli::BoolData>());

    // static ports bypass whitelists
    EXPECT_TRUE(s1.isValid());
    EXPECT_TRUE(s2.isValid());
    EXPECT_EQ(n.port(s1)->typeId, intelli::typeId<intelli::StringData>());
    EXPECT_EQ(n.port(s2)->typeId, intelli::typeId<intelli::StringData>());
}

TEST(DynamicNode, white_list_output_only)
{
    QStringList outputWhiteList = { intelli::typeId<intelli::IntData>() };
    TestDynamicWhiteListNode n{
        intelli::DynamicNode::DynamicInputAndOutput, {}, outputWhiteList
    };

    EXPECT_EQ(n.inputWhitelist(), ::getAllTypeIds());
    EXPECT_EQ(n.outputWhitelist(), outputWhiteList);

    intelli::PortId a = n.addInPort(intelli::typeId<intelli::DoubleData>());
    intelli::PortId b = n.addInPort(intelli::typeId<intelli::BoolData>());
    intelli::PortId c = n.addOutPort(intelli::typeId<intelli::DoubleData>());
    intelli::PortId d = n.addOutPort(intelli::typeId<intelli::BoolData>());
    intelli::PortId s1 = n.addStaticInPort(intelli::typeId<intelli::StringData>());
    intelli::PortId s2 = n.addStaticOutPort(intelli::typeId<intelli::StringData>());

    // adding is allowed, but invalid typeId is converted into valid typeId
    ASSERT_EQ(n.getPorts(intelli::PortType::In).size(), 3);
    EXPECT_TRUE(a.isValid());
    EXPECT_TRUE(b.isValid());
    EXPECT_EQ(n.port(a)->typeId, intelli::typeId<intelli::DoubleData>());
    EXPECT_EQ(n.port(b)->typeId, intelli::typeId<intelli::BoolData>());

    ASSERT_EQ(n.ports(intelli::PortType::Out).size(), 3);
    EXPECT_TRUE(c.isValid());
    EXPECT_TRUE(d.isValid());
    EXPECT_EQ(n.port(c)->typeId, intelli::typeId<intelli::IntData>());
    EXPECT_EQ(n.port(d)->typeId, intelli::typeId<intelli::IntData>());

    // static ports bypass whitelists
    EXPECT_TRUE(s1.isValid());
    EXPECT_TRUE(s2.isValid());
    EXPECT_EQ(n.port(s1)->typeId, intelli::typeId<intelli::StringData>());
    EXPECT_EQ(n.port(s2)->typeId, intelli::typeId<intelli::StringData>());
}

TEST(DynamicNode, white_list_input_and_output)
{
    QStringList inputWhiteList = { intelli::typeId<intelli::DoubleData>() };
    QStringList outputWhiteList = { intelli::typeId<intelli::BoolData>() };
    TestDynamicWhiteListNode n{
        intelli::DynamicNode::DynamicInputAndOutput, inputWhiteList, outputWhiteList
    };

    EXPECT_EQ(n.inputWhitelist(), inputWhiteList);
    EXPECT_EQ(n.outputWhitelist(), outputWhiteList);

    intelli::PortId a = n.addInPort(intelli::typeId<intelli::DoubleData>());
    intelli::PortId b = n.addInPort(intelli::typeId<intelli::BoolData>());
    intelli::PortId c = n.addOutPort(intelli::typeId<intelli::DoubleData>());
    intelli::PortId d = n.addOutPort(intelli::typeId<intelli::IntData>());
    intelli::PortId s1 = n.addStaticInPort(intelli::typeId<intelli::StringData>());
    intelli::PortId s2 = n.addStaticOutPort(intelli::typeId<intelli::StringData>());

    // adding is allowed, but invalid typeId is converted into valid typeId
    ASSERT_EQ(n.getPorts(intelli::PortType::In).size(), 3);
    EXPECT_TRUE(a.isValid());
    EXPECT_TRUE(b.isValid());
    EXPECT_EQ(n.port(a)->typeId, intelli::typeId<intelli::DoubleData>());
    EXPECT_EQ(n.port(b)->typeId, intelli::typeId<intelli::DoubleData>());

    ASSERT_EQ(n.getPorts(intelli::PortType::Out).size(), 3);
    EXPECT_TRUE(c.isValid());
    EXPECT_TRUE(d.isValid());
    EXPECT_EQ(n.port(c)->typeId, intelli::typeId<intelli::BoolData>());
    EXPECT_EQ(n.port(d)->typeId, intelli::typeId<intelli::BoolData>());

    // static ports bypass whitelists
    EXPECT_TRUE(s1.isValid());
    EXPECT_TRUE(s2.isValid());
    EXPECT_EQ(n.port(s1)->typeId, intelli::typeId<intelli::StringData>());
    EXPECT_EQ(n.port(s2)->typeId, intelli::typeId<intelli::StringData>());
}

TEST(DynamicNode, registered_containers_by_option)
{
    TestDynamicWhiteListNode none{intelli::DynamicNode::NoDynamicPorts};
    EXPECT_FALSE(none.findPropertyContainer(S_IN_CONTAINER));
    EXPECT_FALSE(none.findPropertyContainer(S_OUT_CONTAINER));

    TestDynamicWhiteListNode input{intelli::DynamicNode::DynamicInput};
    EXPECT_TRUE(input.findPropertyContainer(S_IN_CONTAINER));
    EXPECT_FALSE(input.findPropertyContainer(S_OUT_CONTAINER));

    TestDynamicWhiteListNode output{intelli::DynamicNode::DynamicOutput};
    EXPECT_FALSE(output.findPropertyContainer(S_IN_CONTAINER));
    EXPECT_TRUE(output.findPropertyContainer(S_OUT_CONTAINER));

    TestDynamicWhiteListNode both{intelli::DynamicNode::DynamicInputAndOutput};
    EXPECT_TRUE(both.findPropertyContainer(S_IN_CONTAINER));
    EXPECT_TRUE(both.findPropertyContainer(S_OUT_CONTAINER));
}

TEST(DynamicNode, static_ports_not_in_dynamic_containers)
{
    TestDynamicWhiteListNode n{intelli::DynamicNode::DynamicInputAndOutput};

    auto sIn  = n.addStaticInPort(intelli::typeId<intelli::DoubleData>());
    auto sOut = n.addStaticOutPort(intelli::typeId<intelli::IntData>());
    auto dIn  = n.addInPort(intelli::typeId<intelli::BoolData>());
    auto dOut = n.addOutPort(intelli::typeId<intelli::StringData>());

    ASSERT_TRUE(sIn.isValid());
    ASSERT_TRUE(sOut.isValid());
    ASSERT_TRUE(dIn.isValid());
    ASSERT_TRUE(dOut.isValid());

    auto* inContainer  = n.findPropertyContainer(S_IN_CONTAINER);
    auto* outContainer = n.findPropertyContainer(S_OUT_CONTAINER);
    ASSERT_TRUE(inContainer);
    ASSERT_TRUE(outContainer);

    ASSERT_EQ(containerSize(inContainer),  1);
    ASSERT_EQ(containerSize(outContainer), 1);

    auto* inEntry  = containerEntry(inContainer,  0);
    auto* outEntry = containerEntry(outContainer, 0);
    ASSERT_TRUE(inEntry);
    ASSERT_TRUE(outEntry);

    EXPECT_EQ(entryPortId(*inEntry),  dIn);
    EXPECT_EQ(entryPortId(*outEntry), dOut);

    EXPECT_FALSE(n.isDynamicPort(sIn));
    EXPECT_FALSE(n.isDynamicPort(sOut));
    EXPECT_TRUE(n.isDynamicPort(dIn));
    EXPECT_TRUE(n.isDynamicPort(dOut));
}

TEST(DynamicNode, port_container_add_remove)
{
    TestDynamicWhiteListNode n{intelli::DynamicNode::DynamicInputAndOutput};

    auto* inContainer  = n.findPropertyContainer(S_IN_CONTAINER);
    auto* outContainer = n.findPropertyContainer(S_OUT_CONTAINER);
    ASSERT_TRUE(inContainer);
    ASSERT_TRUE(outContainer);

    auto in  = n.addInPort(intelli::typeId<intelli::DoubleData>());
    auto out = n.addOutPort(intelli::typeId<intelli::IntData>());

    ASSERT_EQ(containerSize(inContainer),  1);
    ASSERT_EQ(containerSize(outContainer), 1);
    ASSERT_TRUE(containerEntry(inContainer,  0));
    ASSERT_TRUE(containerEntry(outContainer, 0));
    EXPECT_EQ(entryPortId(*containerEntry(inContainer,  0)), in);
    EXPECT_EQ(entryPortId(*containerEntry(outContainer, 0)), out);

    EXPECT_TRUE(n.removePort(in));
    EXPECT_EQ(containerSize(inContainer), 0);
    EXPECT_EQ(n.getPorts(intelli::PortType::In).size(), 0);
    EXPECT_EQ(n.getPorts(intelli::PortType::Out).size(), 1);

    EXPECT_TRUE(n.removePort(out));
    EXPECT_EQ(containerSize(outContainer), 0);
    EXPECT_EQ(n.getPorts(intelli::PortType::Out).size(), 0);

    auto sIn = n.addStaticInPort(intelli::typeId<intelli::StringData>());
    auto dIn = n.addInPort(intelli::typeId<intelli::BoolData>());
    ASSERT_EQ(containerSize(inContainer), 1);
    EXPECT_EQ(entryPortId(*containerEntry(inContainer, 0)), dIn);

    EXPECT_TRUE(n.removePort(sIn));
    EXPECT_EQ(containerSize(inContainer), 1);
    EXPECT_EQ(entryPortId(*containerEntry(inContainer, 0)), dIn);
    EXPECT_EQ(n.getPorts(intelli::PortType::In).size(), 1);

    EXPECT_TRUE(n.removePort(dIn));
    EXPECT_EQ(containerSize(inContainer), 0);
    EXPECT_EQ(n.getPorts(intelli::PortType::In).size(), 0);
}

TEST(DynamicNode, port_container_entry_edit)
{
    TestDynamicWhiteListNode n{intelli::DynamicNode::DynamicInputAndOutput};

    auto in = n.addInPort(intelli::typeId<intelli::DoubleData>());
    auto* inContainer = n.findPropertyContainer(S_IN_CONTAINER);
    ASSERT_TRUE(inContainer);

    auto* entry = containerEntry(inContainer, 0);
    ASSERT_TRUE(entry);

    EXPECT_EQ(entry->getMemberVal<QString>(S_PORT_TYPE),
              intelli::typeId<intelli::DoubleData>());

    entry->setMemberVal(S_PORT_CAPTION, QStringLiteral("from container"));
    entry->setMemberVal(S_PORT_OPTIONAL, false);
    entry->setMemberVal(S_PORT_CAPTION_VISIBLE, false);

    entry = containerEntry(inContainer, 0);
    ASSERT_TRUE(entry);
    auto* p = n.port(in);
    ASSERT_TRUE(p);

    EXPECT_EQ(p->caption, QStringLiteral("from container"));
    EXPECT_FALSE(p->optional);
    EXPECT_FALSE(p->captionVisible);
    EXPECT_EQ(entry->getMemberVal<QString>(S_PORT_CAPTION),
              QStringLiteral("from container"));
    EXPECT_FALSE(entry->getMemberVal<bool>(S_PORT_OPTIONAL));
    EXPECT_FALSE(entry->getMemberVal<bool>(S_PORT_CAPTION_VISIBLE));

    p->typeId = intelli::typeId<intelli::IntData>();
    emit n.portChanged(in);

    entry = containerEntry(inContainer, 0);
    ASSERT_TRUE(entry);
    EXPECT_EQ(entry->getMemberVal<QString>(S_PORT_TYPE),
              intelli::typeId<intelli::IntData>());
    EXPECT_EQ(containerSize(inContainer), 1);
    EXPECT_EQ(n.getPorts(intelli::PortType::In).size(), 1);
}

TEST(DynamicNode, memento_diff_add_remove_ports)
{
    TestDynamicWhiteListNode n{intelli::DynamicNode::DynamicInputAndOutput};

    GtObjectMemento before = n.toMemento();

    auto in = n.addInPort(intelli::typeId<intelli::DoubleData>());
    auto out = n.addOutPort(intelli::typeId<intelli::IntData>());

    auto* inContainer = n.findPropertyContainer(S_IN_CONTAINER);
    auto* outContainer = n.findPropertyContainer(S_OUT_CONTAINER);
    ASSERT_TRUE(inContainer);
    ASSERT_TRUE(outContainer);
    ASSERT_EQ(containerSize(inContainer), 1);
    ASSERT_EQ(containerSize(outContainer), 1);

    GtObjectMemento after = n.toMemento();
    GtObjectMementoDiff diff(before, after);

    ASSERT_TRUE(n.revertDiff(diff));
    EXPECT_EQ(n.getPorts(intelli::PortType::In).size(), 0);
    EXPECT_EQ(n.getPorts(intelli::PortType::Out).size(), 0);
    EXPECT_EQ(containerSize(inContainer), 0);
    EXPECT_EQ(containerSize(outContainer), 0);

    ASSERT_TRUE(n.applyDiff(diff));
    EXPECT_EQ(n.getPorts(intelli::PortType::In).size(), 1);
    EXPECT_EQ(n.getPorts(intelli::PortType::Out).size(), 1);
    EXPECT_EQ(containerSize(inContainer), 1);
    EXPECT_EQ(containerSize(outContainer), 1);

    EXPECT_TRUE(n.port(in));
    EXPECT_TRUE(n.port(out));
    EXPECT_EQ(n.port(in)->id(), in);
    EXPECT_EQ(n.port(out)->id(), out);
}

TEST(DynamicNode, memento_diff_change_port_properties)
{
    TestDynamicWhiteListNode n{intelli::DynamicNode::DynamicInputAndOutput};

    auto in = n.addInPort(intelli::typeId<intelli::DoubleData>());
    auto* inContainer = n.findPropertyContainer(S_IN_CONTAINER);
    ASSERT_TRUE(inContainer);

    auto* entry = containerEntry(inContainer, 0);
    ASSERT_TRUE(entry);

    auto const beforeType = entry->getMemberVal<QString>(S_PORT_TYPE);
    auto const beforeCaption = entry->getMemberVal<QString>(S_PORT_CAPTION);
    auto const beforeOptional = entry->getMemberVal<bool>(S_PORT_OPTIONAL);
    auto const beforeVisible = entry->getMemberVal<bool>(S_PORT_CAPTION_VISIBLE);

    GtObjectMemento before = n.toMemento();

    entry->setMemberVal(S_PORT_TYPE, intelli::typeId<intelli::IntData>());
    entry->setMemberVal(S_PORT_CAPTION, QStringLiteral("changed"));
    entry->setMemberVal(S_PORT_OPTIONAL, false);
    entry->setMemberVal(S_PORT_CAPTION_VISIBLE, false);

    GtObjectMemento after = n.toMemento();
    GtObjectMementoDiff diff(before, after);

    ASSERT_TRUE(n.revertDiff(diff));

    entry = containerEntry(inContainer, 0);
    ASSERT_TRUE(entry);
    auto* p = n.port(in);
    ASSERT_TRUE(p);

    EXPECT_EQ(entry->getMemberVal<QString>(S_PORT_TYPE), beforeType);
    EXPECT_EQ(entry->getMemberVal<QString>(S_PORT_CAPTION), beforeCaption);
    EXPECT_EQ(entry->getMemberVal<bool>(S_PORT_OPTIONAL), beforeOptional);
    EXPECT_EQ(entry->getMemberVal<bool>(S_PORT_CAPTION_VISIBLE), beforeVisible);

    EXPECT_EQ(p->typeId, beforeType);
    EXPECT_EQ(p->caption, beforeCaption);
    EXPECT_EQ(p->optional, beforeOptional);
    EXPECT_EQ(p->captionVisible, beforeVisible);

    ASSERT_TRUE(n.applyDiff(diff));

    entry = containerEntry(inContainer, 0);
    ASSERT_TRUE(entry);
    p = n.port(in);
    ASSERT_TRUE(p);

    EXPECT_EQ(entry->getMemberVal<QString>(S_PORT_TYPE),
              intelli::typeId<intelli::IntData>());
    EXPECT_EQ(entry->getMemberVal<QString>(S_PORT_CAPTION),
              QStringLiteral("changed"));
    EXPECT_FALSE(entry->getMemberVal<bool>(S_PORT_OPTIONAL));
    EXPECT_FALSE(entry->getMemberVal<bool>(S_PORT_CAPTION_VISIBLE));

    EXPECT_EQ(p->typeId, intelli::typeId<intelli::IntData>());
    EXPECT_EQ(p->caption, QStringLiteral("changed"));
    EXPECT_FALSE(p->optional);
    EXPECT_FALSE(p->captionVisible);
}

TEST(DynamicNode, memento_restore_input_only)
{
    TestDynamicInputNode n;

    auto in  = n.addInPort(intelli::typeId<intelli::DoubleData>());
    auto out = n.addOutPort(intelli::typeId<intelli::IntData>());

    ASSERT_TRUE(in.isValid());
    ASSERT_TRUE(out.isValid());
    EXPECT_TRUE(n.isDynamicPort(in));
    EXPECT_FALSE(n.isDynamicPort(out));

    GtObjectMemento memento = n.toMemento();

    auto restoredObject = memento.toObject(*gtObjectFactory);
    auto* restored = qobject_cast<TestDynamicInputNode*>(restoredObject.get());
    ASSERT_TRUE(restored);

    auto* inContainer = restored->findPropertyContainer(S_IN_CONTAINER);
    EXPECT_TRUE(inContainer);
    EXPECT_EQ(restored->findPropertyContainer(S_OUT_CONTAINER), nullptr);

    EXPECT_EQ(restored->getPorts(intelli::PortType::In).size(), 1);
    EXPECT_EQ(restored->getPorts(intelli::PortType::Out).size(), 0);

    auto* p = restored->port(in);
    ASSERT_TRUE(p);
    EXPECT_EQ(p->typeId, intelli::typeId<intelli::DoubleData>());
    EXPECT_TRUE(restored->isDynamicPort(in));
}

TEST(DynamicNode, memento_restore_output_only)
{
    TestDynamicOutputNode n;

    auto in  = n.addInPort(intelli::typeId<intelli::DoubleData>());
    auto out = n.addOutPort(intelli::typeId<intelli::IntData>());

    ASSERT_TRUE(in.isValid());
    ASSERT_TRUE(out.isValid());
    EXPECT_FALSE(n.isDynamicPort(in));
    EXPECT_TRUE(n.isDynamicPort(out));

    GtObjectMemento memento = n.toMemento();

    auto restoredObject = memento.toObject(*gtObjectFactory);
    auto* restored = qobject_cast<TestDynamicOutputNode*>(restoredObject.get());
    ASSERT_TRUE(restored);

    auto* outContainer = restored->findPropertyContainer(S_OUT_CONTAINER);
    EXPECT_TRUE(outContainer);
    EXPECT_EQ(restored->findPropertyContainer(S_IN_CONTAINER), nullptr);

    EXPECT_EQ(restored->getPorts(intelli::PortType::In).size(), 0);
    EXPECT_EQ(restored->getPorts(intelli::PortType::Out).size(), 1);

    auto* p = restored->port(out);
    ASSERT_TRUE(p);
    EXPECT_EQ(p->typeId, intelli::typeId<intelli::IntData>());
    EXPECT_TRUE(restored->isDynamicPort(out));
}

TEST(DynamicNode, unsupported_port_direction_is_static)
{
    TestDynamicWhiteListNode none{intelli::DynamicNode::NoDynamicPorts};

    auto noneIn = none.addInPort(intelli::typeId<intelli::DoubleData>());
    auto noneOut = none.addOutPort(intelli::typeId<intelli::IntData>());

    ASSERT_TRUE(noneIn.isValid());
    ASSERT_TRUE(noneOut.isValid());
    EXPECT_FALSE(none.isDynamicPort(noneIn));
    EXPECT_FALSE(none.isDynamicPort(noneOut));
    EXPECT_EQ(none.findPropertyContainer(S_IN_CONTAINER), nullptr);
    EXPECT_EQ(none.findPropertyContainer(S_OUT_CONTAINER), nullptr);

    TestDynamicWhiteListNode input{intelli::DynamicNode::DynamicInput};

    auto* inputContainer = input.findPropertyContainer(S_IN_CONTAINER);
    ASSERT_TRUE(inputContainer);
    EXPECT_EQ(input.findPropertyContainer(S_OUT_CONTAINER), nullptr);

    auto in = input.addInPort(intelli::typeId<intelli::DoubleData>());
    auto out = input.addOutPort(intelli::typeId<intelli::IntData>());

    ASSERT_TRUE(in.isValid());
    ASSERT_TRUE(out.isValid());
    EXPECT_TRUE(input.isDynamicPort(in));
    EXPECT_FALSE(input.isDynamicPort(out));
    EXPECT_EQ(input.getPorts(intelli::PortType::In).size(), 1);
    EXPECT_EQ(input.getPorts(intelli::PortType::Out).size(), 1);
    EXPECT_EQ(containerSize(inputContainer), 1);
    EXPECT_EQ(input.findPropertyContainer(S_OUT_CONTAINER), nullptr);

    EXPECT_TRUE(input.removePort(out));
    EXPECT_EQ(input.getPorts(intelli::PortType::Out).size(), 0);
    EXPECT_TRUE(input.removePort(in));
    EXPECT_EQ(containerSize(inputContainer), 0);

    TestDynamicWhiteListNode output{intelli::DynamicNode::DynamicOutput};

    auto* outputContainer = output.findPropertyContainer(S_OUT_CONTAINER);
    ASSERT_TRUE(outputContainer);
    EXPECT_EQ(output.findPropertyContainer(S_IN_CONTAINER), nullptr);

    auto outIn = output.addInPort(intelli::typeId<intelli::BoolData>());
    auto outOut = output.addOutPort(intelli::typeId<intelli::IntData>());

    ASSERT_TRUE(outIn.isValid());
    ASSERT_TRUE(outOut.isValid());
    EXPECT_FALSE(output.isDynamicPort(outIn));
    EXPECT_TRUE(output.isDynamicPort(outOut));
    EXPECT_EQ(output.getPorts(intelli::PortType::In).size(), 1);
    EXPECT_EQ(output.getPorts(intelli::PortType::Out).size(), 1);
    EXPECT_EQ(containerSize(outputContainer), 1);
    EXPECT_EQ(output.findPropertyContainer(S_IN_CONTAINER), nullptr);
}

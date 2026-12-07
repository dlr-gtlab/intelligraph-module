/*
 * GTlab IntelliGraph
 *
 *  SPDX-License-Identifier: BSD-3-Clause
 *  SPDX-FileCopyrightText: 2026 German Aerospace Center
 *
 *  Author: Marius Bröcker <marius.broecker@dlr.de>
 */

#include <intelli/gui/graphsceneactioncontext.h>

#include <intelli/gui/graphsceneactioncontext_impl.h>
#include <intelli/gui/graphscene.h>
#include <intelli/gui/graphics/popupitem.h>

using namespace intelli;

GraphSceneActionContext::GraphSceneActionContext(GraphSceneActionContextImpl& impl) :
    m_impl(&impl)
{

}

Graph&
GraphSceneActionContext::graph()
{
    return m_impl->scene->graph();
}

Graph const&
GraphSceneActionContext::graph() const
{
    return m_impl->scene->graph();
}

void
GraphSceneActionContext::selectNewObject(bool value)
{
    m_impl->isUpdatingSelectionEnabled = value;
}

void
GraphSceneActionContext::clearSelection()
{
    m_impl->scene->resetSelection();
}

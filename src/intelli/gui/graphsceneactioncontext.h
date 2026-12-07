/*
 * GTlab IntelliGraph
 *
 *  SPDX-License-Identifier: BSD-3-Clause
 *  SPDX-FileCopyrightText: 2026 German Aerospace Center
 *
 *  Author: Marius Bröcker <marius.broecker@dlr.de>
 */

#ifndef GT_INTELLI_GRAPHSCENEACTIONCONTEXT_H
#define GT_INTELLI_GRAPHSCENEACTIONCONTEXT_H

#include <intelli/exports.h>

namespace intelli
{

class Graph;
class GraphSceneActionContextImpl;

/// Context for scene actions
class GraphSceneActionContext
{
public:

    explicit GraphSceneActionContext(GraphSceneActionContextImpl& impl);
    GraphSceneActionContext(GraphSceneActionContext const&) = delete;
    GraphSceneActionContext& operator=(GraphSceneActionContext const&) = delete;
    ~GraphSceneActionContext() = default;

    /**
     * @brief Returns the parent graph of the selected objects.
     * Must not be deleted.
     * @return Graph
     */
    GT_INTELLI_EXPORT
    Graph& graph();

    /**
     * @brief Returns the parent graph of the selected objects.
     * Must not be deleted.
     * @return Graph
     */
    GT_INTELLI_EXPORT
    Graph const& graph() const;

    /**
     * @brief Tells the scene whether to select added objects. By default
     * this setting is off. New objects are not selected when created. Must be
     * called before
     * @param value Whether to enable or disable selection of new objects
     */
    GT_INTELLI_EXPORT
    void selectNewObject(bool value = true);

    /**
     * @brief Tells the scene to clear the selection
     */
    GT_INTELLI_EXPORT
    void clearSelection();

private:

    GraphSceneActionContextImpl* m_impl;
};

} // namespace intelli

#endif // GT_INTELLI_GRAPHSCENEACTIONCONTEXT_H

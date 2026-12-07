/*
 * GTlab IntelliGraph
 *
 *  SPDX-License-Identifier: BSD-3-Clause
 *  SPDX-FileCopyrightText: 2026 German Aerospace Center
 *
 *  Author: Marius Bröcker <marius.broecker@dlr.de>
 */

#ifndef GT_INTELLI_GRAPHSCENEACTIONCONTEXT_IMPL_H
#define GT_INTELLI_GRAPHSCENEACTIONCONTEXT_IMPL_H

namespace intelli
{

class GraphScene;
class GraphSceneActionContextImpl
{
public:

    explicit GraphSceneActionContextImpl(GraphScene* s) : scene{s} {}

    GraphScene* scene{};
    bool isUpdatingSelectionEnabled{false};
};

} // namespace intelli

#endif // GT_INTELLI_GRAPHSCENEACTIONCONTEXT_IMPL_H

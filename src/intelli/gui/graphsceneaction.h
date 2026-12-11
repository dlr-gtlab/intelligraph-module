/*
 * GTlab IntelliGraph
 *
 *  SPDX-License-Identifier: BSD-3-Clause
 *  SPDX-FileCopyrightText: 2026 German Aerospace Center
 *
 *  Author: Marius Bröcker <marius.broecker@dlr.de>
 */

#ifndef GT_INTELLI_GRAPHSCENEACTION_H
#define GT_INTELLI_GRAPHSCENEACTION_H

#include <intelli/globals.h>
#include <intelli/view.h>
#include <intelli/gui/graphsceneactioncontext.h>
#include <intelli/gui/graphics/interactableobject.h>

#include <QIcon>
#include <QByteArray>
#include <QString>

#include <functional>
#include <utility>

namespace intelli
{

/**
 * @brief The GraphSceneAction class
 * Holds the data for actions that operate on multiple selected objects in a
 * scene
 */
class GraphSceneAction
{
public:

    using ActionMethod =
        std::function<void (View<InteractableGraphicsObject*>, GraphSceneActionContext&)>;
    using VerificationMethod =
        std::function<bool (View<InteractableGraphicsObject const*>, GraphSceneActionContext const&)>;
    using VisibilityMethod   =
        std::function<bool (View<InteractableGraphicsObject const*>, GraphSceneActionContext const&)>;

    GraphSceneAction() = default;

    /**
     * @brief Constructor
     * @param id Id of the action, used for identification and deduplication
     * @param text Text of the action
     * @param method Method to execute
     */
    GraphSceneAction(QByteArray id, QString text, ActionMethod method) :
        m_id(std::move(id)),
        m_text(std::move(text)),
        m_method(std::move(method))
    { }

    /**
     * @brief Returns whether the action is empty and should be considered as
     * a separator
     * @return
     */
    bool empty() const noexcept { return m_text.isEmpty() || !m_method; }

    /**
     * @brief Returns whether the action is a separator
     * @return
     */
    bool isSeparator() const noexcept { return empty(); }

    /**
     * @brief id
     * @return
     */
    QByteArray const& id() const noexcept { return m_id; }

    /* @brief text
     * @return
     */
    QString const& text() const noexcept { return m_text; }

    /**
     * @brief icon
     * @return
     */
    QIcon const& icon() const noexcept { return m_icon; }

    /**
     * @brief Action method.
     * @return Action method
     */
    ActionMethod const& method() const noexcept { return m_method; }

    /**
     * @brief Verification method used to check if action should be enabled.
     * @return Verification method
     */
    VerificationMethod const& verificationMethod() const noexcept { return m_verification; }

    /**
     * @brief Visibility method used to check if action should be visible.
     * @return Visibility method
     */
    VisibilityMethod const& visibilityMethod() const noexcept { return m_visibility; }

    /**
     * @brief Dedicated setter for the UI icon
     * @param icon Icon
     * @return This
     */
    GraphSceneAction& setIcon(QIcon icon) { m_icon = std::move(icon); return *this; }

    /**
     * @brief Dedicated setter for the verification method.
     * @param method Method
     * @return This
     */
    GraphSceneAction& setVerificationMethod(VerificationMethod method)
    {
        m_verification = std::move(method); return *this;
    }

    /**
     * @brief Dedicated setter for the visibility method.
     * @param method Method
     * @return This
     */
    GraphSceneAction& setVisibilityMethod(VisibilityMethod method)
    {
        m_visibility = std::move(method); return *this;
    }

private:

    /// Action id
    QByteArray m_id{};

    /// Action text
    QString m_text{};

    /// Action icon
    QIcon m_icon{};

    /// Action method
    ActionMethod m_method{};

    /// Verification method
    VerificationMethod m_verification{};

    /// Visibility method
    VisibilityMethod m_visibility{};
};

/// Helper class to avoid overwriting existing actions
class GraphSceneActionRef
{
    GraphSceneAction* m_action{};
public:

    explicit GraphSceneActionRef(GraphSceneAction* action = nullptr) :
        m_action(action)
    {}

    /// Returns whether creation was successful
    bool isNull() const noexcept { return !m_action; }

    /// Returns whether creation was successful
    operator bool() const noexcept { return !isNull(); }

    /**
     * @brief Dedicated setter for the UI icon
     * @param icon Icon
     * @return This
     */
    GraphSceneActionRef& setIcon(QIcon icon)
    {
        if (m_action) m_action->setIcon(std::move(icon));
        return *this;
    }

    /**
     * @brief Dedicated setter for the verification method.
     * @param method Method
     * @return This
     */
    GraphSceneActionRef& setVerificationMethod(GraphSceneAction::VerificationMethod method)
    {
        if (m_action) m_action->setVerificationMethod(std::move(method));
        return *this;
    }

    /**
     * @brief Dedicated setter for the visibility method.
     * @param method Method
     * @return This
     */
    GraphSceneActionRef& setVisibilityMethod(GraphSceneAction::VisibilityMethod method)
    {
        if (m_action) m_action->setVisibilityMethod(std::move(method));
        return *this;
    }
};

} // namespace intelli

#endif // GT_INTELLI_GRAPHSCENEACTION_H

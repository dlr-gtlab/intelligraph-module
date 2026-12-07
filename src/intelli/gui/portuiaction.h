/*
 * GTlab IntelliGraph
 *
 *  SPDX-License-Identifier: BSD-3-Clause
 *  SPDX-FileCopyrightText: 2024 German Aerospace Center
 *
 *  Author: Marius Bröcker <marius.broecker@dlr.de>
 */

#ifndef GT_INTELLI_PORTUIACTION_H
#define GT_INTELLI_PORTUIACTION_H

#include <intelli/globals.h>
#include <intelli/node.h>

#include <functional>

#include <QIcon>

namespace intelli
{

/**
 * @brief The PortUIAction class
 * Holds the data for a single port action
 */
class PortUIAction
{
public:

    using ActionMethod       = std::function<void (Node*, PortType, PortIndex)>;
    using VerificationMethod = std::function<bool (Node*, PortType, PortIndex)>;
    using VisibilityMethod   = std::function<bool (Node*, PortType, PortIndex)>;

    using ObjectVerificationMethod = std::function<bool (Node*)>;
    using ObjectVisibilityMethod   = std::function<bool (Node*)>;

    PortUIAction() = default;

    PortUIAction(QString text, ActionMethod method) :
        m_text(std::move(text)), m_method(std::move(method))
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
     * @brief Action method. Must be called with a parent and target objet as
     * parameters
     * @return Action method
     */
    ActionMethod const& method() const noexcept { return m_method; }

    /**
     * @brief Verification method used to check if action should be enabled.
     * Must be called with a parent and target objet as
     * parameters
     * @return Verification method
     */
    VerificationMethod const& verificationMethod() const noexcept { return m_verification; }

    /**
     * @brief Visibility method used to check if action should be visible.
     * Must be called with a parent and target objet as
     * parameters
     * @return Visibility method
     */
    VisibilityMethod const& visibilityMethod() const noexcept { return m_visibility; }

    /**
     * @brief Dedicated setter for the UI icon
     * @param icon Icon
     * @return This
     */
    PortUIAction& setIcon(QIcon icon) { m_icon = std::move(icon); return *this; }

    /**
     * @brief Dedicated setter for the verification method.
     * Function signature must accept a pointer of the target
     * object.
     * @param method Method
     * @return This
     */
    PortUIAction& setVerificationMethod(VerificationMethod method)
    {
        m_verification = std::move(method); return *this;
    }
    /// overload when omitting port index and type
    PortUIAction& setVerificationMethod(ObjectVerificationMethod method)
    {
        m_verification = [m = std::move(method)](GtObject* o, PortType, PortIndex){
            return qobject_cast<Node*>(o) && m(static_cast<Node*>(o));
        };
        return *this;
    }

    /**
     * @brief Dedicated setter for the visibility method. Function signature must accept a pointer of the target
     * object.
     * @param method Method
     * @return This
     */
    PortUIAction& setVisibilityMethod(VisibilityMethod method)
    {
        m_visibility = std::move(method); return *this;
    }
    /// overload when omitting port index and type
    PortUIAction& setVisibilityMethod(ObjectVisibilityMethod method)
    {
        m_visibility = [m = std::move(method)](GtObject* o, PortType, PortIndex){
            return qobject_cast<Node*>(o) && m(static_cast<Node*>(o));
        };
        return *this;
    }

private:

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

} // namespace intelli

#endif // GT_INTELLI_PORTUIACTION_H

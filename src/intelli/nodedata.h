/*
 * GTlab IntelliGraph
 *
 *  SPDX-License-Identifier: BSD-3-Clause
 *  SPDX-FileCopyrightText: 2024 German Aerospace Center
 *
 *  Author: Marius Bröcker <marius.broecker@dlr.de>
 */

#ifndef GT_INTELLI_NODEDATA_H
#define GT_INTELLI_NODEDATA_H

#include <intelli/exports.h>
#include <intelli/globals.h>

#include <tl/optional.hpp>

#include <QMetaMethod>

#include <type_traits>

/// Helper macro to register a list type for a scalar type
#define GT_INTELLI_DECLARE_LIST_TYPE(SCALAR, LIST) \
    template <> \
    struct intelli::list_type<SCALAR> { using type = LIST; }; \
    template <> \
    struct intelli::inner_type<LIST> { using type = SCALAR; };

namespace intelli
{

class InvalidData;
class ListData;

/**
 * @brief The NodeData class. Base class for all node data
 */
class GT_INTELLI_EXPORT NodeData : public QObject
{
    Q_OBJECT

public:

    /**
     * @brief Type name. May be displayed in the editor as a default port caption
     * @return Type name
     */
    QString const& typeName() const noexcept;

    /**
     * @brief Type id of the node data. May be empty if node data is not setup
     * correctly.
     * @return Type id.
     */
    virtual QString typeId() const;

    /**
     * @brief Attempts to invoke the (Q_INVOKABLE) member method `methodName`.
     * @param methodName Name of an invokable method to call
     * @param args Additional optional arguments (use `Q_ARG(type, value), ...`)
     * @return `tl::optional` of T
     */
    template<typename T, typename... Args>
    std::enable_if_t<!std::is_void<T>::value, tl::optional<T>>
    invoke(QString const& methodName, Args&&... args) const
    {
        T var;

        int rtypeId = qMetaTypeId<T>();

        QByteArray const& rtypeName = QMetaType(rtypeId).name();

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        auto&& retArg = Q_RETURN_ARG(T, var);
#else
        // Use normalized metatype name on Qt 5
        auto retArg = QReturnArgument<T>(rtypeName, var);
#endif

        auto* helper = const_cast<NodeData*>(this);

        if (!QMetaObject::invokeMethod(helper,
                                       methodName.toLatin1(),
                                       Qt::DirectConnection,
                                       retArg,
                                       std::forward<Args>(args)...))
        {
            logInvokeError(rtypeName, methodName);
            return {};
        }

        return {var};
    }

protected:

    /**
     * @brief constructor
     * @param typeName Type name
     */
    NodeData(QString typeName);

    static void logInvokeError(QByteArray const& rtypeName,
                               QString const& methodName);

private:

    QString m_typeName;
};

/// Yields the corresponding list type for `T`
template <typename T>
struct list_type;
template <typename T>
// include `intelli/data/list.h`!
using list_type_t = typename list_type<T>::type;
template <typename T>
using list = list_type<T>;

/// Yields the inner type `T` of a list type. If `T` is not a list, yields `void`
template <typename T>
struct inner_type { using type = void; };
template <typename T>
struct inner_type<list_type<T>> { using type = T; };
template <typename T>
using inner_type_t = typename inner_type<T>::type;

/// Unwraps `list_type` else yields `T`
template <typename T>
struct unwrap_type { using type = T; };
template <typename T>
struct unwrap_type<list_type<T>> { using type = list_type_t<T>; };
template <typename T>
using unwrap_type_t = typename unwrap_type<T>::type;

/// Wrapper type for NodeData
template<typename T>
using Ptr = std::shared_ptr<const unwrap_type_t<T>>;
template<typename T>
using NonConstPtr = std::shared_ptr<unwrap_type_t<T>>;

using NodeDataPtr = Ptr<NodeData>;

/// Unwraps `shared_pointer<T>` and yields T else `void`
template <typename T>
struct unwrap_ptr { using type = void; };
template <typename T>
struct unwrap_ptr<std::shared_ptr<T>> { using type = std::remove_cv_t<T>; };
template <typename T>
using unwrap_ptr_t = typename unwrap_ptr<T>::type;

/// Yields whether a type T is a scalar data type
template<typename T>
struct is_scalar_type_impl
    : std::bool_constant<
          // not derived of `ListData`
          !std::is_base_of<ListData, T>::value &&
          // but derived of `NodeData`
          std::is_base_of<NodeData, T>::value &&
          // not abstract / must be default constructible
          std::is_constructible<T>::value> {};
template<typename T>
struct is_scalar_type
    // needed workaround, using non-class type here is UB
    : std::conditional_t<std::is_class<T>::value,
                         is_scalar_type_impl<T>,
                         std::false_type> {};

/// Yields whether a type T is a list data type
template<typename T>
struct is_list_type_impl
    : std::bool_constant<
          // either derived of `ListData`
          std::is_base_of<ListData, T>::value ||
          // or a wrapper type whose inner type is derived of `NodeData`
          is_scalar_type<inner_type_t<T>>::value> {};
template<typename T>
struct is_list_type
    : std::conditional_t<std::is_class<T>::value,
                         // using non-class type in std::is_base_of is UB
                         is_list_type_impl<T>,
                         std::false_type> {};

/// Yields whether a type T has a registered list type
template<typename T>
struct has_list_type
    : std::bool_constant<
          is_scalar_type<T>::value &&
          !std::is_void<list_type_t<T>>::value> {};

/**
 * @brief Returns the type id of a node data class
 * @return Type id
 */
template <typename T,
          typename = std::enable_if_t<is_scalar_type<T>::value>>
inline QString typeId()
{
    return T::staticMetaObject.className();
}

/**
 * @brief Returns the list type id of a node data class
 * @return List type id
 */
template <typename T,
          typename = std::enable_if_t<is_scalar_type<T>::value>>
inline QString listTypeId()
{
    static_assert(has_list_type<T>::value, "`T` has no list type!");
    return QStringLiteral("#list#") + typeId<T>();
}

/**
 * @brief Overload. Returns the list type id of a list node data class
 * @return List type id
 */
template <typename T,
          typename = std::enable_if_t<!is_scalar_type<T>::value>,
          typename = std::enable_if_t<is_list_type<T>::value>>
inline QString typeId()
{
    using U = inner_type_t<T>;
    static_assert(!std::is_same<U, void>::value,
                  "Could not infer inner type of `T`!");
    static_assert(is_scalar_type<U>::value,
                  "inner type of `T` must be a scalar node data type!");
    return listTypeId<U>();
}

/**
 * @brief Constructs NodeData of type T:
 *
 * makeNodeData<IntData>(...);
 *
 * @param args Arguments to initialize node data
 * @return Node data
 */
template <typename T,
          typename ...Args,
         typename = std::enable_if_t<is_scalar_type<T>::value ||
                                     is_list_type<T>::value>>
inline NonConstPtr<T> makeNodeData(Args&&... args)
{
    return std::make_shared<unwrap_type_t<T>>(std::forward<Args>(args)...);
}

/**
 * @brief Wrapper around `typeId<T>()` that returns the associated type-id if
 * it exists or an empty string if no compatible function call exists.
 * @return type-id (may be empty)
 */
template <typename T>
inline QString safeTypeId()
{
    using Inner = inner_type_t<T>;
    if constexpr ((is_list_type<T>::value && ( std::is_same<Inner, InvalidData>::value   ||
                                              !is_scalar_type<Inner>::value)) ||
                  (!is_list_type<T>::value && !is_scalar_type<T>::value))
    {
        return QString{};
    }
    else
    {
        return typeId<T>();
    }
}

/**
 * @brief Attempts to convert `data` to into the desired type. If
 * no conversion exists or the conversion fails, a nullptr is returned.
 * @param data Data to convert
 * @param to Target type Id to convert the data into
 * @return Converted data (may be null)
 */
GT_INTELLI_EXPORT NodeDataPtr convert(NodeDataPtr const& data, TypeId const& to);

/**
 * @brief Convenience function that performs a conversion of `data` into the
 * desired type `T`. If no conversion exists or the conversion fails, a
 * nullptr is returned.
 * @param data Data to convert
 * @return Converted data of type `T` (may be null)
 */
template <typename T>
inline std::shared_ptr<unwrap_type_t<T> const>
convert(NodeDataPtr const& data)
{
    // in case T is an intermediate class we should first use casting
    if constexpr (!std::is_constructible<T>::value)
    {
        if (auto converted = qobject_pointer_cast<unwrap_type_t<T> const>(data))
        {
            return converted;
        }
    }

    return std::static_pointer_cast<unwrap_type_t<T> const>(
        convert(data, safeTypeId<T>())
    );
}

/**
 * @brief The TemplateData class. Helper class to allow for simple extension
 */

template <typename T>
class [[deprecated]] TemplateData : public NodeData
{
public:

    /**
     * @brief getter
     * @return value
     */
    T const& value() const { return m_data; }

protected:

    /**
     * @brief Type name. May be displayed in the editor as a default port caption
     * @param name Type name
     * @param data Data
     */
    [[deprecated("This template class is no longer supported and will be removed"
                 "in a future release. Use 'NodeData' instead and implement the"
                 "'value' function on your own.")]]
    TemplateData(QString typeName, T data = {}) :
        NodeData(std::move(typeName)),
        m_data(std::move(data))
    { }

private:

    T m_data;
};

} // namespace intelli

#endif // GT_INTELLI_NODEDATA_H

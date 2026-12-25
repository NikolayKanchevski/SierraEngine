//
// Created by Nikolay Kanchevski on 18.09.26.
//

#pragma once

#include <ryml.hpp>
#include <ryml_std.hpp>
#include <c4/std/std.hpp>

#include <Sierra/src/Core/Base.h>

namespace SierraEngine
{

    namespace YAML
    {
        void SerializeString(ryml::NodeRef node, std::string_view string);
        void SerializeString(ryml::NodeRef node, std::string string);

        [[nodiscard]] std::optional<std::string> ImportString(ryml::ConstNodeRef node);

        // Floating-point values are written with as many decimals as the precision says, or, without one, with however many it takes to read back exactly the same value
        constexpr std::optional<u8> DEFAULT_PRECISION = 2;

        template<NumericType Numeric>
        [[nodiscard]] std::string FormatNumeric(const Numeric value, const std::optional<u8> precision)
        {
            if constexpr (FloatingPointType<Numeric>)
            {
                if (precision.has_value()) return SR_FORMAT("{0:.{1}f}", value, *precision);
            }

            return SR_FORMAT("{0}", value);
        }

        template<NumericType Numeric>
        void SerializeNumeric(ryml::NodeRef node, const Numeric value, const std::optional<u8> precision)
        {
            node.save(FormatNumeric(value, precision));
            node.set_val_style(ryml::VAL_PLAIN);
        }

        // Overloaded rather than defaulted, so it can still be passed where serializers of a node and value are expected (such as SerializeContainer())
        template<NumericType Numeric>
        void SerializeNumeric(ryml::NodeRef node, const Numeric value)
        {
            SerializeNumeric(node, value, DEFAULT_PRECISION);
        }

        template<NumericType Numeric>
        [[nodiscard]] std::optional<Numeric> ImportNumeric(const ryml::ConstNodeRef node)
        {
            if (node.invalid())
            {
                return std::nullopt;
            }

            Numeric value = { };
            node.load(&value);

            return value;
        }

        template<VectorType Vector>
        void SerializeVector(ryml::NodeRef node, const Vector value, const std::optional<u8> precision = DEFAULT_PRECISION)
        {
            node.set_seq();
            node.set_container_style(ryml::FLOW_SL | ryml::FLOW_SPC);

            for (size i = 0; i < Vector::length(); i++)
            {
                ryml::NodeRef child = node.append_child();

                const std::string_view spacing = i == 0 ? "" : " ";
                child.save(SR_FORMAT("{0}{1}", spacing, FormatNumeric(value[i], precision)));

                child.set_val_style(ryml::VAL_PLAIN);
            }
        }

        template<VectorType Vector>
        [[nodiscard]] std::optional<Vector> ImportVector(const ryml::ConstNodeRef node)
        {
            // Sequences of another length are rejected, as indexing past their end aborts
            if (node.invalid() || !node.is_seq() || node.num_children() != static_cast<size>(Vector::length()))
            {
                return std::nullopt;
            }

            Vector value = { };
            for (size i = 0; i < Vector::length(); i++)
            {
                if (node[i].val_is_null())
                    return std::nullopt;

                node[i].load(&value[i]);
            }

            return value;
        }

        template<EnumType Enum>
        void SerializeEnum(ryml::NodeRef node, const Enum value, std::string_view(*Converter)(Enum))
        {
            SerializeString(node, Converter(value));
        }

        template<EnumType Enum>
        [[nodiscard]] std::optional<Enum> ImportEnum(const ryml::ConstNodeRef node, Enum(*Converter)(std::string_view))
        {
            if (node.invalid())
                return std::nullopt;

            return Converter(*ImportString(node));
        }

        template<typename T>
        void SerializeContainer(ryml::NodeRef node, const std::span<const T> container, void(*Serializer)(ryml::NodeRef, T), const bool singleLine = false)
        {
            node.set_seq();

            if (!container.empty() || singleLine)
            {
                node.set_container_style(ryml::FLOW_SL | ryml::FLOW_SPC);
            }

            for (const T& item : container)
            {
                ryml::NodeRef childNode = node.append_child();

                Serializer(childNode, item);
                childNode.set_val_style(ryml::VAL_PLAIN);
            }
        }

        template<typename T>
        [[nodiscard]] std::optional<std::vector<T>> ImportContainer(const ryml::ConstNodeRef node, std::optional<T>(*Importer)(ryml::ConstNodeRef))
        {
            if (node.invalid())
            {
                return std::nullopt;
            }

            std::vector<T> container = { };
            container.reserve(node.num_children());

            for (const ryml::ConstNodeRef childNode : node.children())
            {
                if (const std::optional<T> item = Importer(childNode); item.has_value())
                {
                    container.emplace_back(*item);
                }
            }

            return container;
        }
    }

}
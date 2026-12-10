#pragma once

#include "Core.hpp"
#include <boost/pfr.hpp>

namespace Pierre
{
    template<typename T>
    concept ReflectableStruct = std::is_aggregate_v<std::remove_cvref_t<T>>;

    template<ReflectableStruct T>
    class StructReflection
    {
    public:
        static constexpr size_t MemberCount = boost::pfr::tuple_size_v<T>;

        template<typename Func>
        static constexpr void ForEachIndex(Func&& func)
        {
            [&]<size_t... Is>(std::index_sequence<Is...>) {
                (func(std::integral_constant<size_t, Is>{}), ...);
            }(std::make_index_sequence<MemberCount>{});
        }

        template<size_t Index, typename Self>
            requires std::same_as<std::remove_cvref_t<Self>, T>
        static constexpr decltype(auto) GetMemberByIndex(Self&& obj,
            std::integral_constant<size_t, Index>) noexcept
        {
            return boost::pfr::get<Index>(std::forward<Self>(obj));
        }
    };
} // namespace Pierre

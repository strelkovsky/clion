#pragma once

template <typename Vertex>
concept  vertex_type = std::is_trivially_copyable_v<Vertex> && std::is_standard_layout_v<Vertex>;

template <typename Element>
concept element_Type = std::same_as<Element, uint16_t> || std::same_as<Element, uint32_t>;

template <vertex_type Vertex, element_Type Element>
struct geometry
{
    std::vector<Vertex>  vertices;
    std::vector<Element> elements;

    // TODO add some functions to be able to expend the geometry easy, something like an append

    auto append(const geometry& other) -> void
    {
        const auto offset = vertices.size();

        vertices.insert(vertices.end(), other.vertices.begin(), other.vertices.end());

        for (const auto element : other.elements)
        {
            elements.emplace_back(element + offset);
        }
    }

    auto clear() -> void
    {
        vertices.clear();
        elements.clear();
    }
};
#ifndef VECTC_HPP
#define VECTC_HPP

#include <tinyxml2.h>
#include <string>
#include <stdexcept>
#include <random>
#include <cstdio>
#include <algorithm>

namespace vectc {

class Document {
private:
    tinyxml2::XMLDocument xml;
    tinyxml2::XMLElement* selected = nullptr;
    double intensity = 1.0;

    tinyxml2::XMLElement* find(
        tinyxml2::XMLNode* node,
        const std::string& id
    ) {
        if (!node) return nullptr;

        for (auto* child = node->FirstChildElement();
             child;
             child = child->NextSiblingElement()) {

            const char* elementId = child->Attribute("id");

            if (elementId && id == elementId)
                return child;

            auto* result = find(child, id);
            if (result) return result;
        }

        return nullptr;
    }

    void requireSelection() {
        if (!selected)
            throw std::runtime_error("VectC: no element selected");
    }

    void transform(const std::string& value) {
        requireSelection();

        const char* existing = selected->Attribute("transform");
        std::string result = existing ? existing : "";

        if (!result.empty()) result += " ";

        result += value;
        selected->SetAttribute("transform", result.c_str());
    }

    std::string randomColor(std::mt19937& rng) {
        std::uniform_int_distribution<int> dist(0, 255);
        char color[8];

        std::snprintf(
            color, sizeof(color),
            "#%02X%02X%02X",
            dist(rng), dist(rng), dist(rng)
        );

        return color;
    }

    void corruptElement(
        tinyxml2::XMLElement* element,
        std::mt19937& rng
    ) {
        if (!element) return;

        std::uniform_real_distribution<double> opacity(
            std::max(0.01, 1.0 - 0.9 * intensity), 1.0
        );

        std::uniform_real_distribution<double> rotation(
            -180.0 * intensity, 180.0 * intensity
        );

        std::uniform_real_distribution<double> scale(
            std::max(0.05, 1.0 - 0.8 * intensity),
            1.0 + 2.0 * intensity
        );

        std::uniform_real_distribution<double> position(
            -200.0 * intensity, 200.0 * intensity
        );

        std::uniform_real_distribution<double> width(
            0.5, 1.0 + 19.0 * intensity
        );

        element->SetAttribute(
            "fill", randomColor(rng).c_str()
        );

        element->SetAttribute(
            "stroke", randomColor(rng).c_str()
        );

        element->SetAttribute("stroke-width", width(rng));
        element->SetAttribute("opacity", opacity(rng));

        std::string t =
            "translate(" + std::to_string(position(rng)) +
            " " + std::to_string(position(rng)) + ") " +
            "rotate(" + std::to_string(rotation(rng)) + ") " +
            "scale(" + std::to_string(scale(rng)) + ")";

        const char* old = element->Attribute("transform");

        if (old)
            t += " " + std::string(old);

        element->SetAttribute("transform", t.c_str());

        for (auto* child = element->FirstChildElement();
             child;
             child = child->NextSiblingElement()) {
            corruptElement(child, rng);
        }
    }

public:

    bool import(const std::string& filename) {
        selected = nullptr;
        xml.Clear();

        return xml.LoadFile(filename.c_str()) == tinyxml2::XML_SUCCESS
            && xml.RootElement()
            && std::string(xml.RootElement()->Name()) == "svg";
    }

    bool exportFile(const std::string& filename) {
        return xml.SaveFile(filename.c_str()) == tinyxml2::XML_SUCCESS;
    }

    void setIntensity(double value) {
        if (value < 0.0 || value > 5.0)
            throw std::runtime_error(
                "VectC: corruption intensity must be between 0 and 5"
            );

        intensity = value;
    }

    void select(const std::string& id) {
        selected = find(xml.RootElement(), id);

        if (!selected)
            throw std::runtime_error("VectC: element not found: " + id);
    }

    void fill(const std::string& color) {
        requireSelection();
        selected->SetAttribute("fill", color.c_str());
    }

    void stroke(const std::string& color) {
        requireSelection();
        selected->SetAttribute("stroke", color.c_str());
    }

    void opacity(double value) {
        requireSelection();
        selected->SetAttribute("opacity", value);
    }

    void move(double x, double y) {
        transform(
            "translate(" + std::to_string(x) +
            " " + std::to_string(y) + ")"
        );
    }

    void scale(double x, double y) {
        transform(
            "scale(" + std::to_string(x) +
            " " + std::to_string(y) + ")"
        );
    }

    void rotate(double degrees) {
        transform("rotate(" + std::to_string(degrees) + ")");
    }

    void duplicate(const std::string& newId) {
        requireSelection();

        if (find(xml.RootElement(), newId))
            throw std::runtime_error("VectC: ID already exists");

        auto* clone = selected->DeepClone(&xml)->ToElement();

        if (!clone)
            throw std::runtime_error("VectC: clone failed");

        clone->SetAttribute("id", newId.c_str());
        selected->Parent()->InsertAfterChild(selected, clone);
        selected = clone;
    }

    void erase() {
        requireSelection();

        auto* parent = selected->Parent();

        if (!parent)
            throw std::runtime_error("VectC: cannot delete root");

        parent->DeleteChild(selected);
        selected = nullptr;
    }

    void clearSelection() {
        selected = nullptr;
    }

    void corrupt(unsigned int seed = std::random_device{}()) {
        if (!xml.RootElement())
            throw std::runtime_error("VectC: no SVG imported");

        std::mt19937 rng(seed);

        for (auto* child = xml.RootElement()->FirstChildElement();
             child;
             child = child->NextSiblingElement()) {
            corruptElement(child, rng);
        }

        selected = nullptr;
    }
};

inline Document document;

}

#define VC_IMPORT(file) vectc::document.import(file)
#define VC_EXPORT(file) vectc::document.exportFile(file)
#define VC_SELECT(id) vectc::document.select(id)
#define VC_FILL(color) vectc::document.fill(color)
#define VC_STROKE(color) vectc::document.stroke(color)
#define VC_OPACITY(value) vectc::document.opacity(value)
#define VC_MOVE(x,y) vectc::document.move(x,y)
#define VC_SCALE(x,y) vectc::document.scale(x,y)
#define VC_ROTATE(degrees) vectc::document.rotate(degrees)
#define VC_DUPLICATE(id) vectc::document.duplicate(id)
#define VC_DELETE() vectc::document.erase()
#define VC_CLEAR_SELECTION() vectc::document.clearSelection()

#define VC_CORRUPTION(value) vectc::document.setIntensity(value)
#define VC_CORRUPT() vectc::document.corrupt()
#define VC_CORRUPT_SEED(seed) vectc::document.corrupt(seed)

#endif

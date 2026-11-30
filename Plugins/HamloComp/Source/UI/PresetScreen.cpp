#include "UI/PresetScreen.h"

#include <algorithm>
#include <array>

#include <juce_audio_processors/juce_audio_processors.h>

#include "UI/BlackSteel.h"

namespace hamlo::ui
{
namespace
{
// design coordinates inside kDesignBounds (336 x 116)
const juce::Rectangle<float> kBezel { 0.0f, 0.0f, 336.0f, 116.0f };
const juce::Rectangle<float> kScreen { 12.0f, 10.0f, 312.0f, 88.0f };
const juce::Rectangle<float> kGenre { 22.0f, 14.0f, 150.0f, 18.0f }, kGroup { 172.0f, 14.0f, 142.0f, 18.0f };
const juce::Rectangle<float> kPrev { 16.0f, 34.0f, 30.0f, 32.0f }, kNext { 290.0f, 34.0f, 30.0f, 32.0f };
const juce::Rectangle<float> kName { 46.0f, 34.0f, 244.0f, 32.0f };
const juce::Rectangle<float> kNote { 22.0f, 72.0f, 236.0f, 18.0f }, kCount { 258.0f, 72.0f, 56.0f, 18.0f };
constexpr const char* kAll = "All";

// the largest size from `size` down to 60 % of it at which `text` fits `width` (the CRT's monospace font)
float fitted(const juce::String& text, float width, float size)
{
    const float full = juce::GlyphArrangement::getStringWidth(juce::Font(steel::monoFont(size)), text);
    return full <= width ? size : juce::jmax(size * 0.6f, size * width / full);
}

void arrow(juce::Graphics& g, juce::Rectangle<float> r, bool left, bool lit)
{
    juce::Path p;
    const auto c = r.getCentre();
    const float w = 7.0f, h = 9.0f;
    if (left)
        p.addTriangle(c.x + w * 0.5f, c.y - h, c.x + w * 0.5f, c.y + h, c.x - w * 0.5f, c.y);
    else
        p.addTriangle(c.x - w * 0.5f, c.y - h, c.x - w * 0.5f, c.y + h, c.x + w * 0.5f, c.y);
    g.setColour(steel::phosphor.withAlpha(lit ? 0.9f : 0.3f));
    g.fillPath(p);
    steel::glow(g, p, steel::phosphor, 1.0f, lit ? 0.6f : 0.2f);
}

// the library's palette: the Black Steel panel, stencil text and the CRT's phosphor as the accent
namespace lib
{
const juce::Colour shade { 0xb0000000 }, face { 0xff1b1e22 }, edge { 0xff3c424a }, deep { 0xff101215 };
const juce::Colour rowA { 0xff13161a }, rowB { 0xff171a1f }, button { 0xff23272d };
constexpr float kWidth = 960.0f, kHeight = 620.0f;
constexpr int kRow = 54;
} // namespace lib
} // namespace

// ---------------------------------------------------------------------------------------------------------------
// The preset library: the whole editor dims, a panel in the middle. Selecting a genre or group also sets the CRT's
// filter, so the arrows keep following what was chosen here after the library is closed.
class PresetScreen::Library final : public juce::Component,
                                    private juce::ListBoxModel,
                                    private juce::KeyListener,
                                    private juce::ComponentListener
{
public:
    explicit Library(PresetScreen& owner) : screen(owner)
    {
        setComponentID("hamlo-preset-library");
        setWantsKeyboardFocus(true);
        panel.painter = [this](juce::Graphics& g) { paintPanel(g); };
        addAndMakeVisible(panel);

        search.setName("Search presets");
        search.setTextToShowWhenEmpty("Search names, genres, groups or descriptions...", steel::stencilDim.withAlpha(0.7f));
        search.setIndents(12, 9);
        search.setFont(juce::Font(steel::monoFont(14.0f)));
        search.onTextChange = [this] { filter(); };
        search.onReturnKey = [this] { apply(list.getSelectedRow(), true); };
        search.onEscapeKey = [this] { close(); };
        search.addKeyListener(this);
        styleEditor(search);
        panel.addAndMakeVisible(search);

        group.setName("Preset group");
        group.onChange = [this]
        {
            if (!filling)
                filter();
        };
        styleCombo(group);
        panel.addAndMakeVisible(group);

        clear.setTooltip("Clear the search and all filters");
        clear.onClick = [this] { reset(); };
        closeButton.setTooltip("Close the library (Esc)");
        closeButton.onClick = [this] { close(); };
        load.onClick = [this] { apply(list.getSelectedRow(), true); };
        for (auto* b : { &clear, &closeButton, &load })
        {
            styleButton(*b);
            panel.addAndMakeVisible(*b);
        }

        static const char* bankLabels[] { "All presets", "Favourites" };
        for (size_t i = 0; i < banks.size(); ++i)
        {
            auto& b = banks[i];
            b.setButtonText(bankLabels[i]);
            b.setClickingTogglesState(true);
            b.setRadioGroupId(8801);
            b.onClick = [this, i]
            {
                bank = static_cast<int>(i);
                filter();
            };
            styleButton(b);
            panel.addAndMakeVisible(b);
        }
        banks[0].setToggleState(true, juce::dontSendNotification);

        list.setModel(this);
        list.setName("Preset results");
        list.setRowHeight(lib::kRow);
        list.setOutlineThickness(0);
        list.setMultipleSelectionEnabled(false);
        list.setColour(juce::ListBox::backgroundColourId, lib::deep);
        list.getVerticalScrollBar().setColour(juce::ScrollBar::thumbColourId, steel::stencilDim.withAlpha(0.45f));
        list.addKeyListener(this);
        panel.addAndMakeVisible(list);

        readFavourites();
        setVisible(false);
    }

    ~Library() override
    {
        list.setModel(nullptr);
        detach();
    }

    // become a child of `target` (the plug-in editor) covering all of it
    void attach(juce::Component& target)
    {
        if (host.getComponent() != &target)
        {
            detach();
            host = &target;
            target.addChildComponent(this);
            target.addComponentListener(this);
        }
        setBounds(target.getLocalBounds());
    }

    void open()
    {
        refresh();
        setVisible(true);
        toFront(false);
        if (isShowing() && getPeer() != nullptr)
            search.grabKeyboardFocus();
    }

    void close()
    {
        setVisible(false);
        if (screen.isShowing())
            screen.repaint();
    }

    // the CRT's program changed (a preset loaded here, by the host or by the arrows)
    void currentChanged()
    {
        if (isVisible())
            list.repaint();
    }

    void resized() override
    {
        const auto area = getLocalBounds().toFloat().reduced(14.0f);
        const float scale = juce::jlimit(0.35f, 1.5f, juce::jmin(area.getWidth() / lib::kWidth, area.getHeight() / lib::kHeight));
        panel.setBounds(0, 0, static_cast<int>(lib::kWidth), static_cast<int>(lib::kHeight));
        panel.setTransform(juce::AffineTransform::scale(scale).translated(area.getCentreX() - lib::kWidth * scale * 0.5f,
                                                                          area.getCentreY() - lib::kHeight * scale * 0.5f));
        layout();
    }

    void paint(juce::Graphics& g) override { g.fillAll(lib::shade); }

    void mouseDown(const juce::MouseEvent&) override { close(); } // a click outside the panel

    bool keyPressed(const juce::KeyPress& key) override { return handleKey(key); }

private:
    struct Panel final : juce::Component
    {
        std::function<void(juce::Graphics&)> painter;
        void paint(juce::Graphics& g) override
        {
            if (painter)
                painter(g);
        }
    };

    // ---- look --------------------------------------------------------------------------------------------------
    static void styleButton(juce::TextButton& b)
    {
        b.setColour(juce::TextButton::buttonColourId, lib::button);
        b.setColour(juce::TextButton::buttonOnColourId, steel::phosphorDim.darker(0.55f));
        b.setColour(juce::TextButton::textColourOffId, steel::stencil.withAlpha(0.85f));
        b.setColour(juce::TextButton::textColourOnId, steel::phosphor);
    }

    static void styleEditor(juce::TextEditor& e)
    {
        e.setColour(juce::TextEditor::backgroundColourId, lib::deep);
        e.setColour(juce::TextEditor::textColourId, steel::stencil);
        e.setColour(juce::TextEditor::outlineColourId, lib::edge);
        e.setColour(juce::TextEditor::focusedOutlineColourId, steel::phosphorDim);
        e.setColour(juce::TextEditor::highlightColourId, steel::phosphor.withAlpha(0.25f));
        e.setColour(juce::TextEditor::highlightedTextColourId, steel::stencil);
        e.setColour(juce::CaretComponent::caretColourId, steel::phosphor);
    }

    static void styleCombo(juce::ComboBox& c)
    {
        c.setColour(juce::ComboBox::backgroundColourId, lib::deep);
        c.setColour(juce::ComboBox::textColourId, steel::stencil);
        c.setColour(juce::ComboBox::outlineColourId, lib::edge);
        c.setColour(juce::ComboBox::arrowColourId, steel::stencilDim);
        c.setColour(juce::ComboBox::focusedOutlineColourId, steel::phosphorDim);
    }

    // design coordinates of the panel (lib::kWidth x lib::kHeight)
    static constexpr int kLeft = 24, kColumn = 172, kRight = 214, kTop = 80;
    int rightEdge() const { return static_cast<int>(lib::kWidth) - 24; }

    void layout()
    {
        const int r = rightEdge(), h = static_cast<int>(lib::kHeight);
        closeButton.setBounds(r - 56, 20, 56, 28);
        search.setBounds(kRight, kTop, r - kRight - 76, 36);
        clear.setBounds(r - 68, kTop, 68, 36);
        group.setBounds(kRight + 62, kTop + 48, 260, 28);
        list.setBounds(kRight, kTop + 88, r - kRight, h - (kTop + 88) - 62);
        load.setBounds(r - 150, h - 50, 150, 34);
        for (size_t i = 0; i < banks.size(); ++i)
            banks[i].setBounds(kLeft, kTop + 22 + static_cast<int>(i) * 32, kColumn, 28);
        // the genre column fills what is left; many genres make the buttons smaller
        const int genreTop = kTop + 22 + 2 * 32 + 40, genreBottom = h - 24;
        const int count = juce::jmax(1, static_cast<int>(genreButtons.size()));
        const int pitch = juce::jlimit(16, 32, (genreBottom - genreTop) / count);
        for (size_t i = 0; i < genreButtons.size(); ++i)
            genreButtons[i]->setBounds(kLeft, genreTop + static_cast<int>(i) * pitch, kColumn, pitch - 4);
    }

    void label(juce::Graphics& g, const juce::String& text, int x, int y, int w = 160) const
    {
        g.setColour(steel::stencilDim);
        g.setFont(juce::Font(steel::monoFont(11.0f)));
        g.drawText(text, x, y, w, 16, juce::Justification::centredLeft);
    }

    void paintPanel(juce::Graphics& g)
    {
        const auto r = panel.getLocalBounds().toFloat();
        g.setColour(lib::face);
        g.fillRoundedRectangle(r, 10.0f);
        g.setColour(lib::edge);
        g.drawRoundedRectangle(r.reduced(0.6f), 10.0f, 1.2f);
        g.setColour(steel::phosphor.withAlpha(0.55f));
        g.fillRect(24.0f, 64.0f, lib::kWidth - 48.0f, 1.0f);

        g.setColour(steel::stencil);
        g.setFont(juce::Font(steel::stencilFont(22.0f)));
        g.drawText("PRESET LIBRARY", 24, 16, 420, 30, juce::Justification::centredLeft);
        g.setColour(steel::stencilDim);
        g.setFont(juce::Font(steel::monoFont(12.0f)));
        g.drawText(pluginName.toUpperCase() + "   " + juce::String(static_cast<int>(screen.entries.size())) + " PRESETS", 24, 42, 520, 18,
                   juce::Justification::centredLeft);

        label(g, "LIBRARY", kLeft, kTop);
        label(g, "GENRE", kLeft, kTop + 22 + 2 * 32 + 20);
        label(g, "GROUP", kRight, kTop + 54, 60);
        g.setColour(steel::stencilDim);
        g.setFont(juce::Font(steel::monoFont(12.0f)));
        g.drawText(juce::String(static_cast<int>(rows.size())) + (rows.size() == 1 ? " preset" : " presets"), rightEdge() - 200, kTop + 54, 200, 18,
                   juce::Justification::centredRight);

        if (rows.empty())
        {
            const auto b = list.getBounds();
            g.setColour(steel::stencil);
            g.setFont(juce::Font(steel::stencilFont(18.0f)));
            g.drawText(bank == 1 && favourites.isEmpty() ? "No favourites yet" : "No matching presets", b.withHeight(60).translated(0, 50),
                       juce::Justification::centred);
            g.setColour(steel::stencilDim);
            g.setFont(juce::Font(steel::monoFont(12.0f)));
            g.drawText(bank == 1 && favourites.isEmpty() ? "Click the star of a preset to add it here." : "Try another word or clear the filters.",
                       b.withHeight(30).translated(0, 105), juce::Justification::centred);
        }

        g.setColour(steel::stencilDim.withAlpha(0.85f));
        g.setFont(juce::Font(steel::monoFont(11.0f)));
        g.drawText(status.isNotEmpty() ? status : juce::String("Click: load   Double-click / Enter: load and close   Star: favourite   Esc: close"),
                   kRight, static_cast<int>(lib::kHeight) - 50, rightEdge() - kRight - 160, 34, juce::Justification::centredLeft);
    }

    // ---- data --------------------------------------------------------------------------------------------------
    static juce::String keyOf(const Entry& e) { return e.genre + "|" + e.group + "|" + e.name; }
    const Entry& entry(int row) const { return screen.entries[rows[static_cast<size_t>(row)]]; }
    int count() const noexcept { return static_cast<int>(rows.size()); }

    void refresh()
    {
        if (auto* editor = screen.findParentComponentOfClass<juce::AudioProcessorEditor>())
            if (auto* processor = editor->getAudioProcessor())
                pluginName = processor->getName();
        if (pluginName.isEmpty())
            pluginName = "Hamlo";
        readFavourites();

        // open on the CRT's genre and group
        selectedGenre = screen.genreFilter == kAll ? juce::String() : screen.genreFilter;
        selectedGroup = screen.groupFilter == kAll ? juce::String() : screen.groupFilter;

        genreButtons.clear();
        for (const auto& genre : screen.genres())
        {
            const bool all = genre == kAll;
            auto b = std::make_unique<juce::TextButton>(all ? juce::String("All genres") : genre);
            b->setClickingTogglesState(true);
            b->setRadioGroupId(8802);
            b->setToggleState(all ? selectedGenre.isEmpty() : selectedGenre == genre, juce::dontSendNotification);
            b->onClick = [this, genre, all]
            {
                selectedGenre = all ? juce::String() : genre;
                selectedGroup = {};
                fillGroups();
                filter();
            };
            styleButton(*b);
            panel.addAndMakeVisible(*b);
            genreButtons.push_back(std::move(b));
        }
        fillGroups();
        filter();
        resized();
    }

    void fillGroups()
    {
        const juce::ScopedValueSetter<bool> guard(filling, true);
        group.clear(juce::dontSendNotification);
        group.addItem("All groups", 1);
        auto list2 = screen.groupsOf(selectedGenre.isEmpty() ? juce::String(kAll) : selectedGenre);
        list2.removeString(kAll);
        group.addItemList(list2, 2);
        const int index = list2.indexOf(selectedGroup);
        if (index < 0)
            selectedGroup = {};
        group.setSelectedId(index < 0 ? 1 : index + 2, juce::dontSendNotification);
    }

    void reset()
    {
        search.clear();
        bank = 0;
        banks[0].setToggleState(true, juce::dontSendNotification);
        selectedGenre = {};
        selectedGroup = {};
        for (size_t i = 0; i < genreButtons.size(); ++i)
            genreButtons[i]->setToggleState(i == 0, juce::dontSendNotification);
        fillGroups();
        filter();
    }

    void filter()
    {
        if (!filling)
            selectedGroup = group.getSelectedId() > 1 ? group.getText() : juce::String();
        // the CRT follows the genre and group chosen here (its arrows step through them)
        screen.setFilter(selectedGenre.isEmpty() ? juce::String(kAll) : selectedGenre, selectedGroup.isEmpty() ? juce::String(kAll) : selectedGroup);

        auto words = juce::StringArray::fromTokens(search.getText().trim(), " \t", "\"");
        words.removeEmptyStrings();
        rows.clear();
        for (size_t i = 0; i < screen.entries.size(); ++i)
        {
            const auto& e = screen.entries[i];
            if (bank == 1 && !favourites.contains(keyOf(e)))
                continue;
            if (selectedGenre.isNotEmpty() && e.genre != selectedGenre)
                continue;
            if (selectedGroup.isNotEmpty() && e.group != selectedGroup)
                continue;
            const auto text = e.name + " " + e.genre + " " + e.group + " " + e.note;
            if (std::any_of(words.begin(), words.end(), [&](const juce::String& w) { return !text.containsIgnoreCase(w); }))
                continue;
            rows.push_back(i);
        }
        list.deselectAllRows();
        list.updateContent();
        int selected = -1;
        for (int i = 0; i < count(); ++i)
            if (entry(i).program == screen.current)
                selected = i;
        if (selected < 0 && count() > 0)
            selected = 0;
        if (selected >= 0)
        {
            list.selectRow(selected);
            list.scrollToEnsureRowIsOnscreen(selected);
        }
        load.setEnabled(count() > 0);
        status = {};
        panel.repaint();
    }

    // ---- favourites (per plug-in, beside the user's other Hamlo settings) ----------------------------------------
    juce::File favouritesFile() const
    {
        return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
            .getChildFile("HamloProd")
            .getChildFile(juce::File::createLegalFileName(pluginName.isEmpty() ? juce::String("Hamlo") : pluginName))
            .getChildFile("PresetFavourites.xml");
    }

    void readFavourites()
    {
        favourites.clear();
        if (pluginName.isEmpty())
            return;
        if (const auto xml = juce::XmlDocument::parse(favouritesFile()))
            if (xml->hasTagName("HamloPresetFavourites"))
                for (const auto* item : xml->getChildIterator())
                    if (item->hasTagName("Favourite"))
                        favourites.addIfNotAlreadyThere(item->getStringAttribute("key"));
    }

    void toggleFavourite(const Entry& e)
    {
        const auto key = keyOf(e);
        if (favourites.contains(key))
            favourites.removeString(key);
        else
            favourites.add(key);
        juce::XmlElement xml("HamloPresetFavourites");
        for (const auto& f : favourites)
            xml.createNewChildElement("Favourite")->setAttribute("key", f);
        const auto file = favouritesFile();
        const bool saved = file.getParentDirectory().createDirectory().wasOk() && xml.writeTo(file);
        const int keep = list.getSelectedRow();
        if (bank == 1)
            filter();
        else
            list.repaintRow(keep);
        if (!saved)
        {
            status = "Could not save favourites";
            panel.repaint();
        }
    }

    // ---- list --------------------------------------------------------------------------------------------------
    int getNumRows() override { return count(); }

    void paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool selected) override
    {
        if (!juce::isPositiveAndBelow(row, count()))
            return;
        const auto& e = entry(row);
        const bool loaded = e.program == screen.current;
        g.fillAll(selected ? steel::phosphor.withAlpha(0.14f) : (row % 2 != 0 ? lib::rowB : lib::rowA));
        if (loaded)
        {
            g.setColour(steel::phosphor);
            g.fillRect(0, 7, 3, height - 14);
        }
        const int textWidth = width - 64;
        g.setColour(loaded ? steel::phosphor : steel::stencil);
        g.setFont(juce::Font(steel::stencilFont(15.0f)));
        g.drawText(e.name + (loaded && screen.modified ? " *" : ""), 14, 5, textWidth, 19, juce::Justification::centredLeft, true);
        g.setColour(steel::stencilDim);
        g.setFont(juce::Font(steel::monoFont(11.0f)));
        g.drawText(e.genre + "  /  " + e.group, 14, 24, textWidth, 13, juce::Justification::centredLeft, true);
        if (e.note.isNotEmpty())
        {
            g.setColour(steel::stencilDim.withAlpha(0.7f));
            g.drawText(e.note, 14, 37, textWidth, 13, juce::Justification::centredLeft, true);
        }
        juce::Path star;
        star.addStar({ static_cast<float>(width - 26), height * 0.5f }, 5, 4.5f, 9.5f);
        const bool favourite = favourites.contains(keyOf(e));
        g.setColour(favourite ? steel::phosphor : steel::stencilDim.withAlpha(0.6f));
        if (favourite)
            g.fillPath(star);
        else
            g.strokePath(star, juce::PathStrokeType(1.0f));
    }

    bool onStar(const juce::MouseEvent& event) const { return event.x >= list.getVisibleRowWidth() - 48; }

    void listBoxItemClicked(int row, const juce::MouseEvent& event) override
    {
        if (!juce::isPositiveAndBelow(row, count()))
            return;
        if (onStar(event))
            toggleFavourite(entry(row));
        else
            apply(row, false);
    }

    void listBoxItemDoubleClicked(int row, const juce::MouseEvent& event) override
    {
        if (!onStar(event))
            apply(row, true);
    }

    void returnKeyPressed(int row) override { apply(row, true); }

    bool keyPressed(const juce::KeyPress& key, juce::Component*) override { return handleKey(key); }

    bool handleKey(const juce::KeyPress& key)
    {
        if (key == juce::KeyPress::escapeKey)
        {
            close();
            return true;
        }
        if (key == juce::KeyPress::returnKey)
        {
            apply(list.getSelectedRow(), true);
            return true;
        }
        if (key == juce::KeyPress::upKey || key == juce::KeyPress::downKey)
        {
            if (count() > 0)
            {
                const int next = juce::jlimit(0, count() - 1, list.getSelectedRow() + (key == juce::KeyPress::upKey ? -1 : 1));
                list.selectRow(next);
                apply(next, false);
            }
            return true;
        }
        if (key.getModifiers().isCommandDown() && key.getKeyCode() == 'F')
        {
            search.grabKeyboardFocus();
            return true;
        }
        return false;
    }

    void apply(int row, bool closeAfter)
    {
        if (!juce::isPositiveAndBelow(row, count()))
            return;
        const int program = entry(row).program;
        if (screen.onSelect)
            screen.onSelect(program);
        list.repaint();
        if (closeAfter)
            close();
    }

    // ---- host editor -------------------------------------------------------------------------------------------
    void detach()
    {
        if (auto* h = host.getComponent())
        {
            h->removeComponentListener(this);
            h->removeChildComponent(this);
        }
        host = nullptr;
    }

    void componentMovedOrResized(juce::Component& c, bool, bool wasResized) override
    {
        if (wasResized && &c == host.getComponent())
            setBounds(c.getLocalBounds());
    }

    void componentBeingDeleted(juce::Component& c) override
    {
        if (&c == host.getComponent())
        {
            c.removeComponentListener(this);
            host = nullptr;
        }
    }

    PresetScreen& screen;
    juce::Component::SafePointer<juce::Component> host;
    Panel panel;
    juce::TextEditor search;
    juce::ComboBox group;
    juce::TextButton clear { "CLEAR" }, closeButton { "ESC" }, load { "LOAD PRESET" };
    std::array<juce::TextButton, 2> banks;
    std::vector<std::unique_ptr<juce::TextButton>> genreButtons;
    juce::ListBox list;
    std::vector<size_t> rows;
    juce::StringArray favourites;
    juce::String pluginName, selectedGenre, selectedGroup, status;
    int bank = 0;
    bool filling = false;
};

// ---------------------------------------------------------------------------------------------------------------
PresetScreen::PresetScreen()
{
    setRepaintsOnMouseActivity(false);
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

PresetScreen::~PresetScreen()
{
    library.reset();
}

void PresetScreen::setEntries(std::vector<Entry> list)
{
    for (auto& e : list)
    {
        if (e.genre.isEmpty())
            e.genre = kFactory;
        if (e.group.isEmpty())
            e.group = "General";
    }
    entries = std::move(list);
    repaint();
}

const PresetScreen::Entry* PresetScreen::entryFor(int program) const
{
    for (const auto& e : entries)
        if (e.program == program)
            return &e;
    return nullptr;
}

void PresetScreen::setCurrent(int program, bool isModified)
{
    if (shown && program == current && isModified == modified)
        return;
    if (program != current || !shown)
        if (const auto* e = entryFor(program))
        {
            // a program chosen elsewhere (the host's list): show its genre and group unless the filter has it
            const bool genreOk = genreFilter == kAll || genreFilter == e->genre;
            const bool groupOk = groupFilter == kAll || groupFilter == e->group;
            if (!genreOk || !groupOk || !shown) // and at first: the screen opens on the program's genre and group
            {
                genreFilter = e->genre;
                groupFilter = e->group;
            }
        }
    current = program;
    modified = isModified;
    shown = true;
    repaint();
    if (library != nullptr)
        library->currentChanged();
}

juce::StringArray PresetScreen::genres() const
{
    juce::StringArray list { kAll };
    for (const auto& e : entries)
        list.addIfNotAlreadyThere(e.genre);
    return list;
}

juce::StringArray PresetScreen::groupsOf(const juce::String& genre) const
{
    juce::StringArray list { kAll };
    for (const auto& e : entries)
        if (genre == kAll || e.genre == genre)
            list.addIfNotAlreadyThere(e.group);
    return list;
}

std::vector<int> PresetScreen::filtered() const
{
    std::vector<int> out;
    for (const auto& e : entries)
        if ((genreFilter == kAll || e.genre == genreFilter) && (groupFilter == kAll || e.group == groupFilter))
            out.push_back(e.program);
    return out;
}

void PresetScreen::setFilter(const juce::String& genre, const juce::String& group)
{
    genreFilter = genres().contains(genre) ? genre : juce::String(kAll);
    groupFilter = groupsOf(genreFilter).contains(group) ? group : juce::String(kAll);
    repaint();
}

void PresetScreen::step(int direction)
{
    const auto list = filtered();
    if (list.empty())
        return;
    const auto it = std::find(list.begin(), list.end(), current);
    int index = 0;
    if (it == list.end())
        index = direction > 0 ? 0 : static_cast<int>(list.size()) - 1;
    else
        index = (static_cast<int>(it - list.begin()) + direction + static_cast<int>(list.size())) % static_cast<int>(list.size());
    if (onSelect)
        onSelect(list[static_cast<size_t>(index)]);
}

void PresetScreen::placeOnStage(juce::Rectangle<float> stage)
{
    const float s = stage.getWidth() / 1180.0f;
    setBounds(juce::Rectangle<float>(stage.getX() + kDesignBounds.getX() * s, stage.getY() + kDesignBounds.getY() * s, kDesignBounds.getWidth() * s,
                                     kDesignBounds.getHeight() * s)
                  .toNearestInt());
}

juce::Point<float> PresetScreen::toDesign(juce::Point<float> p) const
{
    const float s = static_cast<float>(getWidth()) / kDesignBounds.getWidth();
    return p / juce::jmax(0.001f, s);
}

void PresetScreen::paint(juce::Graphics& g)
{
    g.addTransform(juce::AffineTransform::scale(static_cast<float>(getWidth()) / kDesignBounds.getWidth()));
    steel::crtBezel(g, kBezel, kScreen, "PRESETS", kBezel.getBottom() - 15.0f);
    steel::crtBegin(g, kScreen);
    const auto* e = entryFor(current);
    const auto list = filtered();
    steel::crtText(g, genreFilter.toUpperCase(), kGenre, 12.0f, juce::Justification::centredLeft, 0.75f);
    steel::crtText(g, groupFilter.toUpperCase(), kGroup, 12.0f, juce::Justification::centredRight, 0.75f);
    g.setColour(steel::phosphorDim.withAlpha(0.35f));
    g.drawHorizontalLine(juce::roundToInt(kGenre.getBottom() + 1.0f), kScreen.getX() + 6.0f, kScreen.getRight() - 6.0f);
    arrow(g, kPrev, true, !list.empty());
    arrow(g, kNext, false, !list.empty());
    const juce::String name = e != nullptr ? e->name + (modified ? " *" : "") : juce::String(current == 0 ? "Default" : "-");
    steel::crtText(g, name, kName, fitted(name, kName.getWidth(), 17.0f), juce::Justification::centred, 0.95f);
    if (e != nullptr)
        steel::crtText(g, e->note, kNote, fitted(e->note, kNote.getWidth(), 10.5f), juce::Justification::centredLeft, 0.6f);
    const auto at = std::find(list.begin(), list.end(), current);
    const juce::String count = at == list.end() ? "- / " + juce::String(static_cast<int>(list.size()))
                                                : juce::String(static_cast<int>(at - list.begin()) + 1) + " / " + juce::String(static_cast<int>(list.size()));
    steel::crtText(g, count, kCount, 11.0f, juce::Justification::centredRight, 0.7f);
    steel::crtEnd(g, kScreen);
}

void PresetScreen::mouseDown(const juce::MouseEvent& event)
{
    const auto d = toDesign(event.position);
    if (kPrev.contains(d))
        step(-1);
    else if (kNext.contains(d))
        step(1);
    else if (kBezel.contains(d))
        openLibrary();
}

void PresetScreen::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    if (wheel.deltaY != 0.0f)
        step(wheel.deltaY > 0.0f ? -1 : 1);
}

void PresetScreen::openLibrary()
{
    juce::Component* target = findParentComponentOfClass<juce::AudioProcessorEditor>();
    if (target == nullptr)
        target = getTopLevelComponent();
    if (target == nullptr || target == this)
        return;
    if (library == nullptr)
        library = std::make_unique<Library>(*this);
    library->attach(*target);
    library->open();
}

void PresetScreen::closeLibrary()
{
    if (library != nullptr)
        library->close();
}

bool PresetScreen::isLibraryOpen() const
{
    return library != nullptr && library->isVisible();
}
} // namespace hamlo::ui

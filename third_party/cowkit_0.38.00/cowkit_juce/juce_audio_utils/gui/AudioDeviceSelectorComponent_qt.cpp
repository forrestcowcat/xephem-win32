/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_juce: things JUCE has and Qt does not, written from scratch. Class and function names
 * follow JUCE (Raw Material Software) so that ported code keeps its call sites; no JUCE code is used.
 * This file (_qt) needs Qt's own types (QPainterPath, QWidget): Qt 6 (Gui, Widgets).
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat | Spotify: ... | ASOT 1251: ...
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software
 * and associated documentation files, to deal in the software without restriction, subject to
 * the conditions in LICENSE. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND.
 */

#include <cowkit_juce/juce_audio_utils/gui/AudioDeviceSelectorComponent_qt.h>
#include <cowkit_juce/juce_audio_devices/audio_io/AudioDeviceManager_qt.h>
#include <cowkit_juce/juce_audio_devices/audio_io/AudioIODeviceType_qt.h>
#include <cowkit_juce/juce_audio_devices/midi_io/MidiDevices_qt.h>
#include <cowkit_juce/juce_core/text/StringFunctions_qt.h>
#include <cowkit_juce/juce_events/messages/Basics_qt.h>
#include <cowkit_juce/juce_graphics/colour/ColourFunctions_qt.h>
#include <cowkit_juce/juce_graphics/contexts/GraphicsFunctions_qt.h>
#include <cowkit_juce/juce_graphics/fonts/GlyphArrangement_qt.h>
#include <cowkit_juce/juce_graphics/geometry/RectangleFunctions_qt.h>
#include <cowkit_juce/juce_gui_basics/buttons/Button_qt.h>
#include <cowkit_juce/juce_gui_basics/components/ComponentColours_qt.h>
#include <cowkit_juce/juce_gui_basics/components/ComponentFunctions_qt.h>
#include <cowkit_juce/juce_gui_basics/lookandfeel/LookAndFeel_V4_qt.h>
#include <cowkit_juce/juce_gui_basics/lookandfeel/LookAndFeel_qt.h>
#include <cowkit_juce/juce_gui_basics/misc/ColourIds_qt.h>
#include <cowkit_juce/juce_gui_basics/widgets/ComboBox_qt.h>
#include <cowkit_juce/juce_gui_basics/widgets/Label_qt.h>

#include <QKeyEvent>
#include <QListWidget>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPointer>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QStyledItemDelegate>

#include <algorithm>
#include <cmath>

namespace cowkit::juce {

  namespace {
    QString getNoDeviceString() {
      return QStringLiteral("<< none >>");
    }

    int proportionOfWidth(const QWidget& widget, float proportion) {
      return roundToInt(static_cast<float>(widget.width()) * proportion);
    }

    ToggleButton::LookAndFeelMethods& tickBoxLookAndFeel(const QWidget* widget) {
      if (auto* methods = dynamic_cast<ToggleButton::LookAndFeelMethods*>(&getLookAndFeel(widget)))
        return *methods;
      return LookAndFeel_V4::forDrawing();
    }

    // JUCE's ListBox, the part the two lists of the selector use, on Qt's QListWidget: the rows are drawn by
    // paintListBoxItem, clicks go to listBoxItemClicked as JUCE's rows give them (see the header).
    class SelectorListBox : public QListWidget {
      public:
        SelectorListBox() {
          startWithEmptyBounds(this);
          setFrameShape(QFrame::NoFrame);
          setSelectionMode(QAbstractItemView::SingleSelection);
          setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
          setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
          setUniformItemSizes(true);
          setFocusPolicy(Qt::StrongFocus);
          viewport()->setAutoFillBackground(false);
          setItemDelegate(new RowDelegate(this));
          setOutlineThickness(0);
        }

        virtual int getNumRows() = 0;
        virtual void paintListBoxItem(int row, QPainter& g, int width, int height, bool row_is_selected) = 0;
        virtual void listBoxItemClicked(int row, int x) = 0;
        virtual void listBoxItemDoubleClicked(int row) = 0;
        virtual void returnKeyPressed(int row) = 0;
        // (JUCE: what the list's own paint adds -- the "no items" text)
        virtual void paintOverBackground(QPainter& g) { (void)g; }

        int getRowHeight() const noexcept { return row_height_; }
        void setRowHeight(int new_height) {
          new_height = std::max(1, new_height);
          if (row_height_ == new_height)
            return;
          row_height_ = new_height;
          doItemsLayout();
          viewport()->update();
        }

        int getOutlineThickness() const noexcept { return outline_thickness_; }
        void setOutlineThickness(int thickness) {
          outline_thickness_ = thickness;
          setViewportMargins(thickness, thickness, thickness, thickness);
          update();
        }

        void updateContent() {
          // (JUCE: rows that are gone are no longer selected, the rest stay; Qt's list would move the selection
          // of a row it takes away to a neighbour)
          int rows = std::max(0, getNumRows());
          QList<int> kept;
          for (int i = 0; i < std::min(rows, static_cast<int>(count())); ++i) {
            if (item(i)->isSelected())
              kept.append(i);
          }
          {
            QSignalBlocker block(selectionModel());
            while (count() < rows)
              addItem(new QListWidgetItem());
            while (count() > rows)
              delete takeItem(count() - 1);
            clearSelection();
            for (int i : kept)
              item(i)->setSelected(true);
          }
          if (last_row_selected_ >= rows)
            last_row_selected_ = kept.isEmpty() ? -1 : kept.first();
          viewport()->update();
        }

        void selectRow(int row) {
          if (row < 0 || row >= count())
            return;
          setCurrentRow(row, QItemSelectionModel::ClearAndSelect);
          scrollToItem(item(row));
          last_row_selected_ = row;
        }

        bool isRowSelected(int row) const {
          QListWidgetItem* row_item = item(row);
          return row_item != nullptr && row_item->isSelected();
        }

        int getLastRowSelected() const {
          return isRowSelected(last_row_selected_) ? last_row_selected_ : -1;
        }

        // (port-only: the selector's limit for the text the list draws, 0 for none)
        float limitedTextHeight(float height) const {
          auto* selector = findParentComponentOfClass<AudioDeviceSelectorComponent>(this);
          float limit = selector ? selector->getListTextHeightLimit() : 0.0f;
          return limit > 0.0f ? std::min(limit, height) : height;
        }

      protected:
        class RowDelegate : public QStyledItemDelegate {
          public:
            explicit RowDelegate(SelectorListBox* list) : QStyledItemDelegate(list), list_(list) { }

            void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override {
              painter->save();
              painter->translate(option.rect.topLeft());
              painter->setClipRect(QRect(0, 0, option.rect.width(), option.rect.height()));
              list_->paintListBoxItem(index.row(), *painter, option.rect.width(), option.rect.height(),
                                      list_->isRowSelected(index.row()));
              painter->restore();
            }

            QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override {
              (void)option;
              (void)index;
              return QSize(list_->viewport()->width(), list_->getRowHeight());
            }

          private:
            SelectorListBox* list_;
        };

        bool event(QEvent* event) override {
          bool result = QListWidget::event(event);
          if (event->type() == QEvent::Paint && outline_thickness_ > 0) {
            // (JUCE's paintOverChildren: the outline round the whole list)
            QPainter g(this);
            drawRect(g, QRectF(0, 0, width(), height()), static_cast<float>(outline_thickness_),
                     findColour(this, ListBox::outlineColourId));
          }
          return result;
        }

        void paintEvent(QPaintEvent* event) override {
          {
            QPainter g(viewport());
            fillAll(g, findColour(this, ListBox::backgroundColourId));
            g.translate(-outline_thickness_, -outline_thickness_);
            paintOverBackground(g);
          }
          QListWidget::paintEvent(event);
        }

        void mousePressEvent(QMouseEvent* event) override {
          setFocus(Qt::MouseFocusReason);
          pressed_row_ = indexAt(event->position().toPoint()).row();
          select_row_on_mouse_up_ = false;
          double_click_ = false;
          if (pressed_row_ >= 0 && isEnabled()) {
            if (!isRowSelected(pressed_row_))
              performSelection(pressed_row_, event->position().toPoint().x());
            else
              select_row_on_mouse_up_ = true;
          }
          event->accept();
        }

        void mouseDoubleClickEvent(QMouseEvent* event) override {
          // (Qt gives the second press of a double click as this: JUCE's mouseDown, then after the release
          // its mouseDoubleClick)
          mousePressEvent(event);
          double_click_ = pressed_row_ >= 0;
        }

        void mouseMoveEvent(QMouseEvent* event) override {
          event->accept();
        }

        void mouseReleaseEvent(QMouseEvent* event) override {
          int row = pressed_row_;
          if (row >= 0 && isEnabled() && select_row_on_mouse_up_)
            performSelection(row, event->position().toPoint().x());
          if (row >= 0 && isEnabled() && double_click_)
            listBoxItemDoubleClicked(row);
          select_row_on_mouse_up_ = false;
          double_click_ = false;
          event->accept();
        }

        void keyPressEvent(QKeyEvent* event) override {
          int rows = getNumRows();
          int last = getLastRowSelected();
          switch (event->key()) {
            case Qt::Key_Up:
              if (rows > 0)
                selectRow(std::max(0, last - 1));
              break;
            case Qt::Key_Down:
              if (rows > 0)
                selectRow(std::min(rows - 1, last + 1));
              break;
            case Qt::Key_Home:
              if (rows > 0)
                selectRow(0);
              break;
            case Qt::Key_End:
              if (rows > 0)
                selectRow(rows - 1);
              break;
            case Qt::Key_Return:
            case Qt::Key_Enter:
              if (last >= 0)
                returnKeyPressed(last);
              else
                event->ignore();
              return;
            default:
              event->ignore();
              return;
          }
          event->accept();
        }

        void performSelection(int row, int x) {
          selectRow(row);
          listBoxItemClicked(row, x);
        }

        int getTickX() const { return getRowHeight(); }

      private:
        int row_height_ = 22;
        int outline_thickness_ = 0;
        int last_row_selected_ = -1;
        int pressed_row_ = -1;
        bool select_row_on_mouse_up_ = false;
        bool double_click_ = false;
    };

    void drawRowText(QPainter& g, const SelectorListBox& list, const QString& text, int x, int width, int height,
                     bool enabled) {
      QFont font = withHeight(list.font(), list.limitedTextHeight(static_cast<float>(height) * 0.6f));
      g.save();
      g.setPen(withMultipliedAlpha(findColour(&list, ListBox::textColourId, true), enabled ? 1.0f : 0.6f));
      drawText(g, font, text, QRectF(x + 5, 0, width - x - 5, height), Qt::AlignLeft | Qt::AlignVCenter, true);
      g.restore();
    }

    void drawNoItemsText(QPainter& g, const SelectorListBox& list, const QString& message) {
      QFont font = withHeight(list.font(), list.limitedTextHeight(0.5f * static_cast<float>(list.getRowHeight())));
      g.save();
      g.setPen(QColor::fromRgba(0xff808080));   // (JUCE's Colours::grey)
      drawText(g, font, message, QRectF(0, 0, list.width(), list.height() / 2), Qt::AlignCenter, true);
      g.restore();
    }
  } // namespace

  // ---- the MIDI inputs ----

  class AudioDeviceSelectorComponent::MidiInputSelectorComponentListBox : public SelectorListBox {
    public:
      MidiInputSelectorComponentListBox(AudioDeviceManager& dm, const QString& no_items) :
          device_manager_(dm), no_items_message_(no_items) {
        updateDevices();
        updateContent();
        setOutlineThickness(1);
      }

      void updateDevices() {
        items_ = MidiInput::getAvailableDevices();
      }

      int getNumRows() override {
        return static_cast<int>(items_.size());
      }

      void paintListBoxItem(int row, QPainter& g, int width, int height, bool row_is_selected) override {
        if (row < 0 || row >= items_.size())
          return;
        if (row_is_selected)
          fillAll(g, withMultipliedAlpha(findColour(this, TextEditor::highlightColourId), 0.3f));

        const MidiDeviceInfo& item = items_[row];
        bool enabled = device_manager_.isMidiInputDeviceEnabled(item.identifier);

        int x = getTickX();
        float tick_width = static_cast<float>(height) * 0.75f;
        tickBoxLookAndFeel(this).drawTickBox(g, *this, static_cast<float>(x) - tick_width,
                                             (static_cast<float>(height) - tick_width) * 0.5f, tick_width, tick_width,
                                             enabled, true, true, false);
        drawRowText(g, *this, item.name, x, width, height, enabled);
      }

      void listBoxItemClicked(int row, int x) override {
        selectRow(row);
        if (x < getTickX())
          flipEnablement(row);
      }

      void listBoxItemDoubleClicked(int row) override {
        flipEnablement(row);
      }

      void returnKeyPressed(int row) override {
        flipEnablement(row);
      }

      void paintOverBackground(QPainter& g) override {
        if (items_.isEmpty())
          drawNoItemsText(g, *this, no_items_message_);
      }

      int getBestHeight(int preferred_height) {
        int extra = getOutlineThickness() * 2;
        return std::max(getRowHeight() * 2 + extra, std::min(getRowHeight() * getNumRows() + extra, preferred_height));
      }

    private:
      void flipEnablement(int row) {
        if (row < 0 || row >= items_.size())
          return;
        QString identifier = items_[row].identifier;
        device_manager_.setMidiInputDeviceEnabled(identifier, !device_manager_.isMidiInputDeviceEnabled(identifier));
      }

      AudioDeviceManager& device_manager_;
      const QString no_items_message_;
      QList<MidiDeviceInfo> items_;
  };

  // ---- the settings of one device type ----

  struct AudioDeviceSetupDetails {
    AudioDeviceManager* manager = nullptr;
    int minNumInputChannels = 0, maxNumInputChannels = 0;
    int minNumOutputChannels = 0, maxNumOutputChannels = 0;
    bool useStereoPairs = false;
  };

  namespace {
    class ChannelSelectorListBox : public SelectorListBox {
      public:
        enum BoxType {
          audioInputType,
          audioOutputType
        };

        ChannelSelectorListBox(const AudioDeviceSetupDetails& setup_details, BoxType box_type, const QString& no_items_text) :
            setup_(setup_details), type_(box_type), no_items_message_(no_items_text) {
          refresh();
          setOutlineThickness(1);
        }

        void refresh() {
          items_.clear();
          if (AudioIODevice* current_device = setup_.manager->getCurrentAudioDevice()) {
            if (type_ == audioInputType)
              items_ = current_device->getInputChannelNames();
            else if (type_ == audioOutputType)
              items_ = current_device->getOutputChannelNames();

            if (setup_.useStereoPairs) {
              QStringList pairs;
              for (int i = 0; i < items_.size(); i += 2) {
                const QString& name = items_[i];
                if (i + 1 >= items_.size())
                  pairs.append(trim(name));
                else
                  pairs.append(getNameForChannelPair(name, items_[i + 1]));
              }
              items_ = pairs;
            }
          }
          updateContent();
          update();
        }

        int getNumRows() override {
          return static_cast<int>(items_.size());
        }

        void paintListBoxItem(int row, QPainter& g, int width, int height, bool row_is_selected) override {
          (void)row_is_selected;
          if (row < 0 || row >= items_.size())
            return;
          fillAll(g, findColour(this, ListBox::backgroundColourId));

          const QString& item = items_[row];
          bool enabled = false;
          AudioDeviceManager::AudioDeviceSetup config = setup_.manager->getAudioDeviceSetup();

          if (setup_.useStereoPairs) {
            if (type_ == audioInputType)
              enabled = config.inputChannels[row * 2] || config.inputChannels[row * 2 + 1];
            else if (type_ == audioOutputType)
              enabled = config.outputChannels[row * 2] || config.outputChannels[row * 2 + 1];
          }
          else {
            if (type_ == audioInputType)
              enabled = config.inputChannels[row];
            else if (type_ == audioOutputType)
              enabled = config.outputChannels[row];
          }

          int x = getTickX();
          float tick_width = static_cast<float>(height) * 0.75f;
          tickBoxLookAndFeel(this).drawTickBox(g, *this, static_cast<float>(x) - tick_width,
                                               (static_cast<float>(height) - tick_width) * 0.5f, tick_width,
                                               tick_width, enabled, true, true, false);
          drawRowText(g, *this, item, x, width, height, enabled);
        }

        void listBoxItemClicked(int row, int x) override {
          selectRow(row);
          if (x < getTickX())
            flipEnablement(row);
        }

        void listBoxItemDoubleClicked(int row) override {
          flipEnablement(row);
        }

        void returnKeyPressed(int row) override {
          flipEnablement(row);
        }

        void paintOverBackground(QPainter& g) override {
          if (items_.isEmpty())
            drawNoItemsText(g, *this, no_items_message_);
        }

        int getBestHeight(int max_height) {
          int rows_limit = std::max(2, max_height / getRowHeight());
          return getRowHeight() * std::clamp(getNumRows(), 2, rows_limit) + getOutlineThickness() * 2;
        }

      private:
        static QString getNameForChannelPair(const QString& name1, const QString& name2) {
          QString common_bit;
          for (int j = 0; j < name1.length(); ++j) {
            if (name1.left(j).compare(name2.left(j), Qt::CaseInsensitive) == 0)
              common_bit = name1.left(j);
          }
          // (only split the name at a space: "input 11" + "input 12" must not become "input 11 + 2")
          while (!common_bit.isEmpty() && !common_bit.back().isSpace())
            common_bit.chop(1);
          return trim(name1) + " + " + trim(name2.mid(common_bit.length()));
        }

        void flipEnablement(int row) {
          if (row < 0 || row >= items_.size())
            return;
          AudioDeviceManager::AudioDeviceSetup config = setup_.manager->getAudioDeviceSetup();

          if (setup_.useStereoPairs) {
            BigInteger bits;
            BigInteger& original = (type_ == audioInputType ? config.inputChannels : config.outputChannels);
            for (int i = 0; i < 256; i += 2)
              bits.setBit(i / 2, original[i] || original[i + 1]);

            if (type_ == audioInputType) {
              config.useDefaultInputChannels = false;
              flipBit(bits, row, setup_.minNumInputChannels / 2, setup_.maxNumInputChannels / 2);
            }
            else {
              config.useDefaultOutputChannels = false;
              flipBit(bits, row, setup_.minNumOutputChannels / 2, setup_.maxNumOutputChannels / 2);
            }

            for (int i = 0; i < 256; ++i)
              original.setBit(i, bits[i / 2]);
          }
          else {
            if (type_ == audioInputType) {
              config.useDefaultInputChannels = false;
              flipBit(config.inputChannels, row, setup_.minNumInputChannels, setup_.maxNumInputChannels);
            }
            else {
              config.useDefaultOutputChannels = false;
              flipBit(config.outputChannels, row, setup_.minNumOutputChannels, setup_.maxNumOutputChannels);
            }
          }

          setup_.manager->setAudioDeviceSetup(config, true);
        }

        static void flipBit(BigInteger& chans, int index, int min_number, int max_number) {
          int num_active = chans.countNumberOfSetBits();
          if (chans[index]) {
            if (num_active > min_number)
              chans.setBit(index, false);
          }
          else {
            if (num_active >= max_number) {
              int first_active_chan = chans.findNextSetBit(0);
              chans.clearBit(index > first_active_chan ? first_active_chan : chans.getHighestBit());
            }
            chans.setBit(index, true);
          }
        }

        const AudioDeviceSetupDetails setup_;
        const BoxType type_;
        const QString no_items_message_;
        QStringList items_;
    };
  } // namespace

  class AudioDeviceSettingsPanel : public QWidget, private ChangeListener {
    public:
      AudioDeviceSettingsPanel(AudioIODeviceType& t, AudioDeviceSetupDetails& setup_details,
                               bool hide_advanced_options_with_button) :
          type_(t), setup_(setup_details) {
        startWithEmptyBounds(this);
        if (hide_advanced_options_with_button) {
          show_advanced_settings_button_ = std::make_unique<TextButton>("Show advanced settings...");
          addAndMakeVisible(this, show_advanced_settings_button_.get());
          show_advanced_settings_button_->setClickingTogglesState(true);
          show_advanced_settings_button_->onClick = [this] { toggleAdvancedSettings(); };
        }

        type_.scanForDevices();
        setup_.manager->addChangeListener(this);
      }

      ~AudioDeviceSettingsPanel() override {
        setup_.manager->removeChangeListener(this);
      }

      void resized() {
        auto* parent = findParentComponentOfClass<AudioDeviceSelectorComponent>(this);
        if (parent == nullptr)
          return;

        QRect r(proportionOfWidth(*this, 0.35f), 0, proportionOfWidth(*this, 0.6f), 3000);
        const int max_list_box_height = 100;
        const int h = parent->getItemHeight();
        const int space = h / 4;

        if (output_device_drop_down_ != nullptr) {
          QRect row = removeFromTop(r, h);
          if (test_button_ != nullptr) {
            test_button_->changeWidthToFitText(h);
            setBounds(test_button_.get(), removeFromRight(row, test_button_->width()));
            removeFromRight(row, space);
          }
          setBounds(output_device_drop_down_.get(), row);
          removeFromTop(r, space);
        }

        if (input_device_drop_down_ != nullptr) {
          QRect row = removeFromTop(r, h);
          // NOT PORTED YET (the input level meter): its place is kept
          removeFromRight(row, test_button_ != nullptr ? test_button_->width() : row.width() / 6);
          removeFromRight(row, space);
          setBounds(input_device_drop_down_.get(), row);
          removeFromTop(r, space);
        }

        if (output_chan_list_ != nullptr) {
          output_chan_list_->setRowHeight(std::min(22, h));
          setBounds(output_chan_list_.get(), removeFromTop(r, output_chan_list_->getBestHeight(max_list_box_height)));
          QRect list = output_chan_list_->geometry();
          setBounds(output_chan_label_.get(), QRect(0, getCentreY(list) - h / 2, r.x(), h));
          removeFromTop(r, space);
        }

        if (input_chan_list_ != nullptr) {
          input_chan_list_->setRowHeight(std::min(22, h));
          setBounds(input_chan_list_.get(), removeFromTop(r, input_chan_list_->getBestHeight(max_list_box_height)));
          QRect list = input_chan_list_->geometry();
          setBounds(input_chan_label_.get(), QRect(0, getCentreY(list) - h / 2, r.x(), h));
          removeFromTop(r, space);
        }

        removeFromTop(r, space * 2);

        if (show_advanced_settings_button_ != nullptr && sample_rate_drop_down_ != nullptr &&
            buffer_size_drop_down_ != nullptr) {
          setBounds(show_advanced_settings_button_.get(), removeFromTop(r, h));
          removeFromTop(r, space);
          show_advanced_settings_button_->changeWidthToFitText();
        }

        bool advanced_settings_visible = show_advanced_settings_button_ == nullptr ||
                                         show_advanced_settings_button_->getToggleState();

        if (sample_rate_drop_down_ != nullptr) {
          sample_rate_drop_down_->setVisible(advanced_settings_visible);
          if (advanced_settings_visible) {
            setBounds(sample_rate_drop_down_.get(), removeFromTop(r, h));
            removeFromTop(r, space);
          }
        }

        if (buffer_size_drop_down_ != nullptr) {
          buffer_size_drop_down_->setVisible(advanced_settings_visible);
          if (advanced_settings_visible) {
            setBounds(buffer_size_drop_down_.get(), removeFromTop(r, h));
            removeFromTop(r, space);
          }
        }

        removeFromTop(r, space);

        if (show_ui_button_ != nullptr || reset_device_button_ != nullptr) {
          QRect buttons = removeFromTop(r, h);
          if (show_ui_button_ != nullptr) {
            show_ui_button_->setVisible(advanced_settings_visible);
            show_ui_button_->changeWidthToFitText(h);
            setBounds(show_ui_button_.get(), removeFromLeft(buttons, show_ui_button_->width()));
            removeFromLeft(buttons, space);
          }
          if (reset_device_button_ != nullptr) {
            reset_device_button_->setVisible(advanced_settings_visible);
            reset_device_button_->changeWidthToFitText(h);
            setBounds(reset_device_button_.get(), removeFromLeft(buttons, reset_device_button_->width()));
          }
          removeFromTop(r, space);
        }

        setBounds(this, QRect(x(), y(), width(), r.y()));
      }

      void updateConfig(bool update_output_device, bool update_input_device, bool update_sample_rate,
                        bool update_buffer_size) {
        AudioDeviceManager::AudioDeviceSetup config = setup_.manager->getAudioDeviceSetup();
        QString error;

        if (update_output_device || update_input_device) {
          if (output_device_drop_down_ != nullptr)
            config.outputDeviceName = output_device_drop_down_->getSelectedId() < 0 ? QString()
                                                                                    : output_device_drop_down_->getText();
          if (input_device_drop_down_ != nullptr)
            config.inputDeviceName = input_device_drop_down_->getSelectedId() < 0 ? QString()
                                                                                  : input_device_drop_down_->getText();
          if (!type_.hasSeparateInputsAndOutputs())
            config.inputDeviceName = config.outputDeviceName;

          if (update_input_device)
            config.useDefaultInputChannels = true;
          else
            config.useDefaultOutputChannels = true;

          error = setup_.manager->setAudioDeviceSetup(config, true);

          showCorrectDeviceName(input_device_drop_down_.get(), true);
          showCorrectDeviceName(output_device_drop_down_.get(), false);

          updateControlPanelButton();
          resized();
        }
        else if (update_sample_rate) {
          if (sample_rate_drop_down_->getSelectedId() > 0) {
            config.sampleRate = sample_rate_drop_down_->getSelectedId();
            error = setup_.manager->setAudioDeviceSetup(config, true);
          }
        }
        else if (update_buffer_size) {
          if (buffer_size_drop_down_->getSelectedId() > 0) {
            config.bufferSize = buffer_size_drop_down_->getSelectedId();
            error = setup_.manager->setAudioDeviceSetup(config, true);
          }
        }

        if (!error.isEmpty()) {
          // (JUCE: AlertWindow::showMessageBoxAsync with the warning icon)
          auto* box = new QMessageBox(QMessageBox::Warning, "Error when trying to open audio device!", error,
                                      QMessageBox::Ok);
          box->setAttribute(Qt::WA_DeleteOnClose);
          box->setObjectName("cowkit_audio_device_error");
          box->show();
        }
        resized();
      }

      void updateAllControls() {
        updateOutputsComboBox();
        updateInputsComboBox();

        updateControlPanelButton();
        updateResetButton();

        if (AudioIODevice* current_device = setup_.manager->getCurrentAudioDevice()) {
          if (setup_.maxNumOutputChannels > 0 &&
              setup_.minNumOutputChannels < current_device->getOutputChannelNames().size()) {
            if (output_chan_list_ == nullptr) {
              output_chan_list_ = std::make_unique<ChannelSelectorListBox>(setup_, ChannelSelectorListBox::audioOutputType,
                                                                           "(no audio output channels found)");
              addAndMakeVisible(this, output_chan_list_.get());
              output_chan_label_ = std::make_unique<Label>(QString(), "Active output channels:");
              output_chan_label_->setJustificationType(Qt::AlignRight | Qt::AlignVCenter);
              output_chan_label_->attachToComponent(output_chan_list_.get(), true);
            }
            output_chan_list_->refresh();
          }
          else {
            output_chan_label_.reset();
            output_chan_list_.reset();
          }

          if (setup_.maxNumInputChannels > 0 &&
              setup_.minNumInputChannels < current_device->getInputChannelNames().size()) {
            if (input_chan_list_ == nullptr) {
              input_chan_list_ = std::make_unique<ChannelSelectorListBox>(setup_, ChannelSelectorListBox::audioInputType,
                                                                          "(no audio input channels found)");
              addAndMakeVisible(this, input_chan_list_.get());
              input_chan_label_ = std::make_unique<Label>(QString(), "Active input channels:");
              input_chan_label_->setJustificationType(Qt::AlignRight | Qt::AlignVCenter);
              input_chan_label_->attachToComponent(input_chan_list_.get(), true);
            }
            input_chan_list_->refresh();
          }
          else {
            input_chan_label_.reset();
            input_chan_list_.reset();
          }

          updateSampleRateComboBox(current_device);
          updateBufferSizeComboBox(current_device);
        }
        else {
          input_chan_label_.reset();
          output_chan_label_.reset();
          sample_rate_label_.reset();
          buffer_size_label_.reset();

          input_chan_list_.reset();
          output_chan_list_.reset();
          sample_rate_drop_down_.reset();
          buffer_size_drop_down_.reset();

          if (output_device_drop_down_ != nullptr)
            output_device_drop_down_->setSelectedId(-1, dontSendNotification);
          if (input_device_drop_down_ != nullptr)
            input_device_drop_down_->setSelectedId(-1, dontSendNotification);
        }

        sendLookAndFeelChange(this);
        resized();
        setBounds(this, QRect(x(), y(), width(), getLowestY() + 4));
      }

    protected:
      void resizeEvent(QResizeEvent* event) override {
        QWidget::resizeEvent(event);
        resized();
      }

    private:
      void changeListenerCallback(ChangeBroadcaster* source) override {
        (void)source;
        updateAllControls();
      }

      bool showDeviceControlPanel() {
        if (AudioIODevice* device = setup_.manager->getCurrentAudioDevice())
          return device->showControlPanel();
        return false;
      }

      void toggleAdvancedSettings() {
        show_advanced_settings_button_->setButtonText(
            QString(show_advanced_settings_button_->getToggleState() ? "Hide " : "Show ") + "advanced settings...");
        resized();
      }

      void showDeviceUIPanel() {
        if (showDeviceControlPanel()) {
          setup_.manager->closeAudioDevice();
          setup_.manager->restartLastAudioDevice();
          window()->raise();
          window()->activateWindow();
        }
      }

      void playTestSound() {
        setup_.manager->playTestSound();
      }

      void resetDevice() {
        setup_.manager->closeAudioDevice();
        setup_.manager->restartLastAudioDevice();
      }

      void showCorrectDeviceName(ComboBox* box, bool is_input) {
        if (box == nullptr)
          return;
        AudioIODevice* current_device = setup_.manager->getCurrentAudioDevice();
        int index = type_.getIndexOfDevice(current_device, is_input);
        box->setSelectedId(index < 0 ? index : index + 1, dontSendNotification);
        if (test_button_ != nullptr && !is_input)
          test_button_->setEnabled(index >= 0);
      }

      void addNamesToDeviceBox(ComboBox& combo, bool is_inputs) {
        const QStringList devices = type_.getDeviceNames(is_inputs);
        combo.clear(dontSendNotification);
        for (int i = 0; i < devices.size(); ++i)
          combo.addItem(devices[i], i + 1);
        combo.addItem(getNoDeviceString(), -1);
        combo.setSelectedId(-1, dontSendNotification);
      }

      int getLowestY() const {
        int y = 0;
        for (QObject* object : children()) {
          if (auto* child = qobject_cast<QWidget*>(object))
            y = std::max(y, child->geometry().y() + child->geometry().height());
        }
        return y;
      }

      void updateControlPanelButton() {
        AudioIODevice* current_device = setup_.manager->getCurrentAudioDevice();
        show_ui_button_.reset();
        if (current_device != nullptr && current_device->hasControlPanel()) {
          show_ui_button_ = std::make_unique<TextButton>("Control Panel", "Opens the device's own control panel");
          addAndMakeVisible(this, show_ui_button_.get());
          show_ui_button_->onClick = [this] { showDeviceUIPanel(); };
        }
        resized();
      }

      void updateResetButton() {
        if (AudioIODevice* current_device = setup_.manager->getCurrentAudioDevice()) {
          if (current_device->hasControlPanel()) {
            if (reset_device_button_ == nullptr) {
              reset_device_button_ = std::make_unique<TextButton>(
                  "Reset Device", "Resets the audio interface - sometimes needed after changing a device's "
                                  "properties in its custom control panel");
              addAndMakeVisible(this, reset_device_button_.get());
              reset_device_button_->onClick = [this] { resetDevice(); };
              resized();
            }
            return;
          }
        }
        reset_device_button_.reset();
      }

      void updateOutputsComboBox() {
        if (setup_.maxNumOutputChannels > 0 || !type_.hasSeparateInputsAndOutputs()) {
          if (output_device_drop_down_ == nullptr) {
            output_device_drop_down_ = std::make_unique<ComboBox>();
            output_device_drop_down_->onChange = [this] { updateConfig(true, false, false, false); };
            addAndMakeVisible(this, output_device_drop_down_.get());

            output_device_label_ = std::make_unique<Label>(QString(), type_.hasSeparateInputsAndOutputs() ? "Output:"
                                                                                                          : "Device:");
            output_device_label_->attachToComponent(output_device_drop_down_.get(), true);

            if (setup_.maxNumOutputChannels > 0) {
              test_button_ = std::make_unique<TextButton>("Test", "Plays a test tone");
              addAndMakeVisible(this, test_button_.get());
              test_button_->onClick = [this] { playTestSound(); };
            }
          }
          addNamesToDeviceBox(*output_device_drop_down_, false);
        }
        showCorrectDeviceName(output_device_drop_down_.get(), false);
      }

      void updateInputsComboBox() {
        if (setup_.maxNumInputChannels > 0 && type_.hasSeparateInputsAndOutputs()) {
          if (input_device_drop_down_ == nullptr) {
            input_device_drop_down_ = std::make_unique<ComboBox>();
            input_device_drop_down_->onChange = [this] { updateConfig(false, true, false, false); };
            addAndMakeVisible(this, input_device_drop_down_.get());

            input_device_label_ = std::make_unique<Label>(QString(), "Input:");
            input_device_label_->attachToComponent(input_device_drop_down_.get(), true);
          }
          addNamesToDeviceBox(*input_device_drop_down_, true);
        }
        showCorrectDeviceName(input_device_drop_down_.get(), true);
      }

      void updateSampleRateComboBox(AudioIODevice* current_device) {
        if (sample_rate_drop_down_ == nullptr) {
          sample_rate_drop_down_ = std::make_unique<ComboBox>();
          addAndMakeVisible(this, sample_rate_drop_down_.get());
          sample_rate_label_ = std::make_unique<Label>(QString(), "Sample rate:");
          sample_rate_label_->attachToComponent(sample_rate_drop_down_.get(), true);
        }
        else {
          sample_rate_drop_down_->clear();
          sample_rate_drop_down_->onChange = nullptr;
        }

        for (double rate : current_device->getAvailableSampleRates()) {
          int int_rate = roundToInt(rate);
          sample_rate_drop_down_->addItem(QString::number(int_rate) + " Hz", int_rate);
        }

        sample_rate_drop_down_->setSelectedId(roundToInt(current_device->getCurrentSampleRate()), dontSendNotification);
        sample_rate_drop_down_->onChange = [this] { updateConfig(false, false, true, false); };
      }

      void updateBufferSizeComboBox(AudioIODevice* current_device) {
        if (buffer_size_drop_down_ == nullptr) {
          buffer_size_drop_down_ = std::make_unique<ComboBox>();
          addAndMakeVisible(this, buffer_size_drop_down_.get());
          buffer_size_label_ = std::make_unique<Label>(QString(), "Audio buffer size:");
          buffer_size_label_->attachToComponent(buffer_size_drop_down_.get(), true);
        }
        else {
          buffer_size_drop_down_->clear();
          buffer_size_drop_down_->onChange = nullptr;
        }

        double current_rate = current_device->getCurrentSampleRate();
        if (current_rate == 0)
          current_rate = 48000.0;

        for (int buffer_size : current_device->getAvailableBufferSizes()) {
          QString milliseconds = QString::number(buffer_size * 1000.0 / current_rate, 'f', 1);
          buffer_size_drop_down_->addItem(QString::number(buffer_size) + " samples (" + milliseconds + " ms)",
                                          buffer_size);
        }

        buffer_size_drop_down_->setSelectedId(current_device->getCurrentBufferSizeSamples(), dontSendNotification);
        buffer_size_drop_down_->onChange = [this] { updateConfig(false, false, false, true); };
      }

      AudioIODeviceType& type_;
      const AudioDeviceSetupDetails setup_;

      std::unique_ptr<ComboBox> output_device_drop_down_, input_device_drop_down_, sample_rate_drop_down_,
          buffer_size_drop_down_;
      std::unique_ptr<Label> output_device_label_, input_device_label_, sample_rate_label_, buffer_size_label_,
          input_chan_label_, output_chan_label_;
      std::unique_ptr<TextButton> test_button_;
      std::unique_ptr<TextButton> show_ui_button_, show_advanced_settings_button_, reset_device_button_;
      std::unique_ptr<ChannelSelectorListBox> input_chan_list_, output_chan_list_;
  };

  // ---- the selector ----

  AudioDeviceSelectorComponent::AudioDeviceSelectorComponent(AudioDeviceManager& dm,
                                                             int min_input_channels_to_use, int max_input_channels_to_use,
                                                             int min_output_channels_to_use, int max_output_channels_to_use,
                                                             bool show_midi_input_options, bool show_midi_output_selector,
                                                             bool show_channels_as_stereo_pairs_to_use,
                                                             bool hide_advanced_options_with_button_to_use) :
      deviceManager(dm),
      min_output_channels_(min_output_channels_to_use), max_output_channels_(max_output_channels_to_use),
      min_input_channels_(min_input_channels_to_use), max_input_channels_(max_input_channels_to_use),
      show_channels_as_stereo_pairs_(show_channels_as_stereo_pairs_to_use),
      hide_advanced_options_with_button_(hide_advanced_options_with_button_to_use) {
    startWithEmptyBounds(this);

    const auto& types = deviceManager.getAvailableDeviceTypes();
    if (types.size() > 1) {
      device_type_drop_down_ = std::make_unique<ComboBox>();
      for (size_t i = 0; i < types.size(); ++i)
        device_type_drop_down_->addItem(types[i]->getTypeName(), static_cast<int>(i) + 1);

      addAndMakeVisible(this, device_type_drop_down_.get());
      device_type_drop_down_->onChange = [this] { updateDeviceType(); };

      device_type_drop_down_label_ = std::make_unique<Label>(QString(), "Audio device type:");
      device_type_drop_down_label_->setJustificationType(Qt::AlignRight | Qt::AlignVCenter);
      device_type_drop_down_label_->attachToComponent(device_type_drop_down_.get(), true);
    }

    if (show_midi_input_options) {
      midi_inputs_list_ = std::make_unique<MidiInputSelectorComponentListBox>(deviceManager, "(No MIDI inputs available)");
      addAndMakeVisible(this, midi_inputs_list_.get());

      midi_inputs_label_ = std::make_unique<Label>(QString(), "Active MIDI inputs:");
      midi_inputs_label_->setJustificationType(Qt::AlignRight | Qt::AlignTop);
      midi_inputs_label_->attachToComponent(midi_inputs_list_.get(), true);
      // (the Bluetooth MIDI button: JUCE's BluetoothMidiDevicePairingDialogue is iOS / Android only)
    }

    // NOT PORTED YET: the MIDI output selector (CowKit has no MIDI output)
    (void)show_midi_output_selector;

    deviceManager.addChangeListener(this);
    updateAllControls();
    connect(&timer_, &QTimer::timeout, this, [this] { timerCallback(); });
    timer_.start(1000);
  }

  AudioDeviceSelectorComponent::~AudioDeviceSelectorComponent() {
    deviceManager.removeChangeListener(this);
  }

  QListWidget* AudioDeviceSelectorComponent::getMidiInputSelectorListBox() const noexcept {
    return midi_inputs_list_.get();
  }

  void AudioDeviceSelectorComponent::setItemHeight(int item_height) {
    item_height_ = item_height;
    resized();
  }

  void AudioDeviceSelectorComponent::setListTextHeightLimit(float max_height) {
    list_text_height_limit_ = max_height;
    update();
  }

  void AudioDeviceSelectorComponent::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    resized();
  }

  void AudioDeviceSelectorComponent::resized() {
    QRect r(proportionOfWidth(*this, 0.35f), 15, proportionOfWidth(*this, 0.6f), 3000);
    int space = item_height_ / 4;

    if (device_type_drop_down_ != nullptr) {
      setBounds(device_type_drop_down_.get(), removeFromTop(r, item_height_));
      removeFromTop(r, space * 3);
    }

    if (audio_device_settings_comp_ != nullptr) {
      static_cast<AudioDeviceSettingsPanel*>(audio_device_settings_comp_.get())->resized();
      QRect settings = removeFromTop(r, audio_device_settings_comp_->height());
      setBounds(audio_device_settings_comp_.get(), QRect(0, settings.y(), width(), settings.height()));
      removeFromTop(r, space);
    }

    if (midi_inputs_list_ != nullptr) {
      midi_inputs_list_->setRowHeight(std::min(22, item_height_));
      int preferred = std::min(item_height_ * 8, height() - r.y() - space - item_height_);
      setBounds(midi_inputs_list_.get(), removeFromTop(r, midi_inputs_list_->getBestHeight(preferred)));
      removeFromTop(r, space);
    }

    removeFromTop(r, item_height_);
    setBounds(this, QRect(x(), y(), width(), r.y()));
  }

  void AudioDeviceSelectorComponent::timerCallback() {
    // (JUCE's own TODO: the manager sends no change message when MIDI devices change, so everything is
    // brought up to date once a second)
    updateAllControls();
  }

  void AudioDeviceSelectorComponent::updateDeviceType() {
    const auto& types = deviceManager.getAvailableDeviceTypes();
    int index = device_type_drop_down_->getSelectedId() - 1;
    if (index >= 0 && static_cast<size_t>(index) < types.size()) {
      AudioIODeviceType* type = types[static_cast<size_t>(index)].get();
      audio_device_settings_comp_.reset();
      deviceManager.setCurrentAudioDeviceType(type->getTypeName(), true);
      updateAllControls();   // (needed in case the type has not actually changed)
    }
  }

  void AudioDeviceSelectorComponent::updateMidiOutput() {
    // NOT PORTED YET (no MIDI output)
  }

  void AudioDeviceSelectorComponent::handleBluetoothButton() {
    // (iOS / Android only in JUCE)
  }

  void AudioDeviceSelectorComponent::changeListenerCallback(ChangeBroadcaster* source) {
    (void)source;
    updateAllControls();
  }

  void AudioDeviceSelectorComponent::updateAllControls() {
    if (device_type_drop_down_ != nullptr)
      device_type_drop_down_->setText(deviceManager.getCurrentAudioDeviceType(), dontSendNotification);

    if (audio_device_settings_comp_ == nullptr ||
        audio_device_settings_comp_type_ != deviceManager.getCurrentAudioDeviceType()) {
      audio_device_settings_comp_type_ = deviceManager.getCurrentAudioDeviceType();
      audio_device_settings_comp_.reset();

      const auto& types = deviceManager.getAvailableDeviceTypes();
      int index = device_type_drop_down_ == nullptr ? 0 : device_type_drop_down_->getSelectedId() - 1;
      if (index >= 0 && static_cast<size_t>(index) < types.size()) {
        AudioDeviceSetupDetails details;
        details.manager = &deviceManager;
        details.minNumInputChannels = min_input_channels_;
        details.maxNumInputChannels = max_input_channels_;
        details.minNumOutputChannels = min_output_channels_;
        details.maxNumOutputChannels = max_output_channels_;
        details.useStereoPairs = show_channels_as_stereo_pairs_;

        auto* panel = new AudioDeviceSettingsPanel(*types[static_cast<size_t>(index)], details,
                                                   hide_advanced_options_with_button_);
        audio_device_settings_comp_.reset(panel);
        addAndMakeVisible(this, panel);
        panel->updateAllControls();
      }
    }

    if (midi_inputs_list_ != nullptr) {
      midi_inputs_list_->updateDevices();
      midi_inputs_list_->updateContent();
      midi_inputs_list_->update();
    }

    resized();
  }

} // namespace cowkit::juce

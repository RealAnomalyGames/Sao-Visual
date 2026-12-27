from __future__ import annotations

import sys
import json
import shutil
from pathlib import Path

from PySide6.QtCore import Qt, QSize, QUrl
from PySide6.QtGui import (
    QAction,
    QPixmap,
    QIcon,
    QFont,
)
from PySide6.QtWidgets import (
    QApplication,
    QMainWindow,
    QWidget,
    QVBoxLayout,
    QHBoxLayout,
    QGridLayout,
    QSplitter,
    QTreeWidget,
    QTreeWidgetItem,
    QListWidget,
    QListWidgetItem,
    QLabel,
    QPushButton,
    QLineEdit,
    QSpinBox,
    QCheckBox,
    QComboBox,
    QTabWidget,
    QGroupBox,
    QFormLayout,
    QFileDialog,
    QMessageBox,
    QInputDialog,
    QMenu,
    QStatusBar,
    QToolBar,
    QHeaderView,
    QTableWidget,
    QTableWidgetItem,
    QAbstractItemView,
    QScrollArea,
)

from PySide6.QtMultimedia import QMediaPlayer, QAudioOutput

ROOT = Path(__file__).resolve().parents[2]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from core.objects import SaoProject, safe_name


STYLE = """
QMainWindow, QWidget {
    background-color: #D4D0C8;
    color: #000000;
    font-family: Tahoma;
    font-size: 9pt;
}

QMenuBar {
    background-color: #D4D0C8;
    border-bottom: 1px solid #808080;
}

QMenuBar::item {
    padding: 4px 8px;
    background: transparent;
}

QMenuBar::item:selected {
    background-color: #000080;
    color: white;
}

QMenu {
    background-color: #D4D0C8;
    border: 1px solid #404040;
}

QMenu::item {
    padding: 5px 25px;
}

QMenu::item:selected {
    background-color: #000080;
    color: white;
}

QPushButton {
    background-color: #D4D0C8;
    border-top: 2px solid #FFFFFF;
    border-left: 2px solid #FFFFFF;
    border-right: 2px solid #404040;
    border-bottom: 2px solid #404040;
    padding: 4px 9px;
    min-height: 20px;
}

QPushButton:pressed {
    border-top: 2px solid #404040;
    border-left: 2px solid #404040;
    border-right: 2px solid #FFFFFF;
    border-bottom: 2px solid #FFFFFF;
}

QPushButton:disabled {
    color: #808080;
}

QLineEdit, QSpinBox, QComboBox, QTreeWidget,
QListWidget, QTableWidget {
    background-color: #FFFFFF;
    border-top: 2px solid #404040;
    border-left: 2px solid #404040;
    border-right: 2px solid #FFFFFF;
    border-bottom: 2px solid #FFFFFF;
    selection-background-color: #000080;
    selection-color: #FFFFFF;
    padding: 3px;
}

QGroupBox {
    border: 1px solid #808080;
    margin-top: 10px;
    padding: 8px;
}

QGroupBox::title {
    subcontrol-origin: margin;
    left: 8px;
    padding: 0 4px;
}

QTabWidget::pane {
    border: 2px groove #FFFFFF;
    background: #D4D0C8;
}

QTabBar::tab {
    background: #C0C0C0;
    border: 1px solid #808080;
    padding: 5px 12px;
    margin-right: 2px;
}

QTabBar::tab:selected {
    background: #D4D0C8;
    border-bottom: 1px solid #D4D0C8;
}

QToolBar {
    background: #D4D0C8;
    border-bottom: 1px solid #808080;
    spacing: 4px;
    padding: 3px;
}

QStatusBar {
    background: #D4D0C8;
    border-top: 1px solid #808080;
}

QHeaderView::section {
    background: #D4D0C8;
    border: 1px solid #808080;
    padding: 4px;
}

QScrollArea {
    border: none;
}

QTreeWidget::item, QListWidget::item {
    padding: 3px;
}
"""


class ObjectEditor(QMainWindow):
    def __init__(self, project_file: str | None = None):
        super().__init__()

        self.project: SaoProject | None = None
        self.current_object_path: Path | None = None
        self.current_object: dict | None = None
        self.loading = False
        self.modified = False
        

        self.setWindowTitle("Sao Object Editor")
        self.resize(1250, 780)
        self.setMinimumSize(950, 620)

        self.build_interface()
        self.build_menus()
        self.build_toolbar()

        self.audio_output = QAudioOutput(self)
        self.audio_player = QMediaPlayer(self)
        self.audio_player.setAudioOutput(self.audio_output)

        if project_file:
            self.open_project(project_file)

        self.update_enabled_state()

    # ---------------------------------------------------------
    # Interface
    # ---------------------------------------------------------

    def build_interface(self):
        central = QWidget()
        self.setCentralWidget(central)

        root_layout = QVBoxLayout(central)
        root_layout.setContentsMargins(5, 5, 5, 5)

        self.project_label = QLabel("No project open")
        self.project_label.setStyleSheet(
            "background: #000080; color: white; "
            "padding: 6px; font-weight: bold;"
        )
        root_layout.addWidget(self.project_label)

        splitter = QSplitter(Qt.Horizontal)
        root_layout.addWidget(splitter, 1)

        # Left panel
        left = QWidget()
        left_layout = QVBoxLayout(left)
        left_layout.setContentsMargins(2, 2, 2, 2)

        object_group = QGroupBox("Game Objects")
        object_layout = QVBoxLayout(object_group)

        self.object_list = QTreeWidget()
        self.object_list.setHeaderHidden(True)
        self.object_list.itemSelectionChanged.connect(
            self.select_object
        )
        object_layout.addWidget(self.object_list)

        object_buttons = QHBoxLayout()

        self.new_object_button = QPushButton("New")
        self.duplicate_object_button = QPushButton("Duplicate")
        self.delete_object_button = QPushButton("Delete")

        self.new_object_button.clicked.connect(self.create_object)
        self.duplicate_object_button.clicked.connect(self.duplicate_object)
        self.delete_object_button.clicked.connect(self.delete_object)

        object_buttons.addWidget(self.new_object_button)
        object_buttons.addWidget(self.duplicate_object_button)
        object_buttons.addWidget(self.delete_object_button)

        object_layout.addLayout(object_buttons)
        left_layout.addWidget(object_group, 2)

        asset_group = QGroupBox("Asset Explorer")
        asset_layout = QVBoxLayout(asset_group)

        self.asset_tree = QTreeWidget()
        self.asset_tree.setHeaderHidden(True)
        self.asset_tree.itemSelectionChanged.connect(
            self.select_asset
        )
        asset_layout.addWidget(self.asset_tree)

        asset_buttons = QHBoxLayout()

        self.import_button = QPushButton("Import...")
        self.refresh_button = QPushButton("Refresh")

        self.import_button.clicked.connect(self.import_assets)
        self.refresh_button.clicked.connect(self.refresh_assets)

        asset_buttons.addWidget(self.import_button)
        asset_buttons.addWidget(self.refresh_button)

        asset_layout.addLayout(asset_buttons)
        left_layout.addWidget(asset_group, 3)

        splitter.addWidget(left)

        # Center panel
        center = QWidget()
        center_layout = QVBoxLayout(center)
        center_layout.setContentsMargins(3, 2, 3, 2)

        self.editor_tabs = QTabWidget()

        self.general_tab = QWidget()
        self.build_general_tab()
        self.editor_tabs.addTab(self.general_tab, "Object")

        self.properties_tab = QWidget()
        self.build_properties_tab()
        self.editor_tabs.addTab(self.properties_tab, "Properties")

        self.assets_tab = QWidget()
        self.build_assets_tab()
        self.editor_tabs.addTab(self.assets_tab, "Assets")

        center_layout.addWidget(self.editor_tabs)

        splitter.addWidget(center)

        # Right panel
        right = QWidget()
        right_layout = QVBoxLayout(right)
        right_layout.setContentsMargins(3, 2, 2, 2)

        preview_group = QGroupBox("Preview")
        preview_layout = QVBoxLayout(preview_group)

        self.preview_label = QLabel("Select an object")
        self.preview_label.setAlignment(Qt.AlignCenter)
        self.preview_label.setMinimumSize(230, 230)
        self.preview_label.setStyleSheet(
            "background-color: #FFFFFF;"
            "border: 2px inset #808080;"
        )
        self.preview_label.setScaledContents(False)

        preview_layout.addWidget(self.preview_label)

        self.preview_info = QLabel("")
        self.preview_info.setAlignment(Qt.AlignCenter)
        preview_layout.addWidget(self.preview_info)

        right_layout.addWidget(preview_group)

        selected_group = QGroupBox("Selected Resource")
        selected_layout = QVBoxLayout(selected_group)

        self.resource_name = QLabel("None")
        self.resource_name.setWordWrap(True)
        self.resource_type = QLabel("")
        self.resource_path = QLabel("")
        self.resource_path.setWordWrap(True)

        selected_layout.addWidget(self.resource_name)
        selected_layout.addWidget(self.resource_type)
        selected_layout.addWidget(self.resource_path)

        right_layout.addWidget(selected_group)

        self.validate_button = QPushButton("Validate Project")
        self.validate_button.clicked.connect(self.validate_project)
        right_layout.addWidget(self.validate_button)

        right_layout.addStretch()

        splitter.addWidget(right)

        splitter.setSizes([300, 650, 300])

        self.setStatusBar(QStatusBar())
        self.statusBar().showMessage("Ready")

    def build_general_tab(self):
        layout = QVBoxLayout(self.general_tab)

        group = QGroupBox("Object Information")
        form = QFormLayout(group)

        self.name_edit = QLineEdit()
        self.name_edit.textChanged.connect(self.object_changed)

        self.sprite_combo = QComboBox()
        self.sprite_combo.currentIndexChanged.connect(
            self.sprite_changed
        )

        self.width_spin = QSpinBox()
        self.width_spin.setRange(1, 100000)
        self.width_spin.valueChanged.connect(self.object_changed)

        self.height_spin = QSpinBox()
        self.height_spin.setRange(1, 100000)
        self.height_spin.valueChanged.connect(self.object_changed)

        self.origin_x_spin = QSpinBox()
        self.origin_x_spin.setRange(-100000, 100000)
        self.origin_x_spin.valueChanged.connect(self.object_changed)

        self.origin_y_spin = QSpinBox()
        self.origin_y_spin.setRange(-100000, 100000)
        self.origin_y_spin.valueChanged.connect(self.object_changed)

        self.depth_spin = QSpinBox()
        self.depth_spin.setRange(-100000, 100000)
        self.depth_spin.valueChanged.connect(self.object_changed)

        form.addRow("Object Name:", self.name_edit)
        form.addRow("Sprite:", self.sprite_combo)
        form.addRow("Width:", self.width_spin)
        form.addRow("Height:", self.height_spin)
        form.addRow("Origin X:", self.origin_x_spin)
        form.addRow("Origin Y:", self.origin_y_spin)
        form.addRow("Depth:", self.depth_spin)

        layout.addWidget(group)

        flags = QGroupBox("Object Behavior")
        flags_layout = QVBoxLayout(flags)

        self.visible_check = QCheckBox("Visible")
        self.solid_check = QCheckBox("Solid")
        self.collision_check = QCheckBox("Enable Collision")

        for checkbox in (
            self.visible_check,
            self.solid_check,
            self.collision_check,
        ):
            checkbox.stateChanged.connect(self.object_changed)
            flags_layout.addWidget(checkbox)

        collision_form = QFormLayout()

        self.collision_shape = QComboBox()
        self.collision_shape.addItems([
            "rectangle",
            "circle",
        ])
        self.collision_shape.currentIndexChanged.connect(
            self.object_changed
        )

        collision_form.addRow(
            "Collision Shape:",
            self.collision_shape,
        )

        flags_layout.addLayout(collision_form)
        layout.addWidget(flags)

        layout.addStretch()

    def build_properties_tab(self):
        layout = QVBoxLayout(self.properties_tab)

        description = QLabel(
            "Custom properties are stored with the object definition "
            "and can be used by future Sao Visual editors and scripts."
        )
        description.setWordWrap(True)
        layout.addWidget(description)

        self.custom_table = QTableWidget(0, 3)
        self.custom_table.setHorizontalHeaderLabels([
            "Property",
            "Type",
            "Value",
        ])
        self.custom_table.horizontalHeader().setSectionResizeMode(
            QHeaderView.Stretch
        )
        self.custom_table.setSelectionBehavior(
            QAbstractItemView.SelectRows
        )
        layout.addWidget(self.custom_table)

        buttons = QHBoxLayout()

        add_button = QPushButton("Add Property")
        remove_button = QPushButton("Remove Property")

        add_button.clicked.connect(self.add_custom_property)
        remove_button.clicked.connect(self.remove_custom_property)

        buttons.addWidget(add_button)
        buttons.addWidget(remove_button)

        layout.addLayout(buttons)

    def build_assets_tab(self):
        layout = QVBoxLayout(self.assets_tab)

        self.asset_detail_label = QLabel(
            "Select an asset in the Asset Explorer."
        )
        self.asset_detail_label.setWordWrap(True)
        layout.addWidget(self.asset_detail_label)

        self.asset_preview = QLabel("No preview")
        self.asset_preview.setAlignment(Qt.AlignCenter)
        self.asset_preview.setMinimumHeight(260)
        self.asset_preview.setStyleSheet(
            "background: white; border: 2px inset #808080;"
        )
        layout.addWidget(self.asset_preview, 1)

        buttons = QHBoxLayout()

        self.assign_asset_button = QPushButton("Assign to Object")
        self.open_asset_button = QPushButton("Open Asset Location")

        self.play_audio_button = QPushButton("Play Sound")
        self.stop_audio_button = QPushButton("Stop")

        self.play_audio_button.clicked.connect(self.play_selected_audio)
        self.stop_audio_button.clicked.connect(self.stop_audio)

        buttons.addWidget(self.play_audio_button)
        buttons.addWidget(self.stop_audio_button)

        self.assign_asset_button.clicked.connect(
            self.assign_selected_asset
        )
        self.open_asset_button.clicked.connect(
            self.open_selected_asset_location
        )

        buttons.addWidget(self.assign_asset_button)
        buttons.addWidget(self.open_asset_button)

        layout.addLayout(buttons)

    def build_menus(self):
        file_menu = self.menuBar().addMenu("&File")

        new_project = QAction("Open Project...", self)
        new_project.setShortcut("Ctrl+O")
        new_project.triggered.connect(self.choose_project)
        file_menu.addAction(new_project)

        file_menu.addSeparator()

        save_action = QAction("Save Object", self)
        save_action.setShortcut("Ctrl+S")
        save_action.triggered.connect(self.save_object)
        file_menu.addAction(save_action)

        file_menu.addSeparator()

        exit_action = QAction("Exit", self)
        exit_action.triggered.connect(self.close)
        file_menu.addAction(exit_action)

        object_menu = self.menuBar().addMenu("&Object")

        create_action = QAction("New Object", self)
        create_action.setShortcut("Ctrl+N")
        create_action.triggered.connect(self.create_object)
        object_menu.addAction(create_action)

        duplicate_action = QAction("Duplicate Object", self)
        duplicate_action.triggered.connect(self.duplicate_object)
        object_menu.addAction(duplicate_action)

        rename_action = QAction("Rename Object", self)
        rename_action.triggered.connect(self.rename_object)
        object_menu.addAction(rename_action)

        delete_action = QAction("Delete Object", self)
        delete_action.triggered.connect(self.delete_object)
        object_menu.addAction(delete_action)

        assets_menu = self.menuBar().addMenu("&Assets")

        import_action = QAction("Import Assets...", self)
        import_action.triggered.connect(self.import_assets)
        assets_menu.addAction(import_action)

        refresh_action = QAction("Refresh Asset Explorer", self)
        refresh_action.triggered.connect(self.refresh_assets)
        assets_menu.addAction(refresh_action)

        help_menu = self.menuBar().addMenu("&Help")

        about_action = QAction("About Sao Object Editor", self)
        about_action.triggered.connect(self.show_about)
        help_menu.addAction(about_action)

    def build_toolbar(self):
        toolbar = QToolBar("Main Toolbar")
        toolbar.setIconSize(QSize(18, 18))
        self.addToolBar(toolbar)

        open_action = QAction("Open Project", self)
        open_action.triggered.connect(self.choose_project)

        save_action = QAction("Save Object", self)
        save_action.triggered.connect(self.save_object)

        new_action = QAction("New Object", self)
        new_action.triggered.connect(self.create_object)

        import_action = QAction("Import Assets", self)
        import_action.triggered.connect(self.import_assets)

        toolbar.addAction(open_action)
        toolbar.addAction(save_action)
        toolbar.addSeparator()
        toolbar.addAction(new_action)
        toolbar.addAction(import_action)

    # ---------------------------------------------------------
    # Project handling
    # ---------------------------------------------------------

    def choose_project(self):
        path, _ = QFileDialog.getOpenFileName(
            self,
            "Open Sao Visual Project",
            "",
            "Sao Visual Projects (*.svproj)",
        )

        if path:
            self.open_project(path)

    def open_project(self, path: str):
        try:
            self.project = SaoProject(path)
        except Exception as error:
            QMessageBox.critical(
                self,
                "Project Error",
                str(error),
            )
            return

        self.current_object_path = None
        self.current_object = None
        self.modified = False

        self.project_label.setText(
            f"Project: {self.project.name}"
        )

        self.setWindowTitle(
            f"Sao Object Editor - {self.project.name}"
        )

        self.refresh_objects()
        self.refresh_assets()
        self.clear_editor()

        self.statusBar().showMessage(
            f"Opened project: {self.project.name}",
            4000,
        )

        self.update_enabled_state()

    def update_enabled_state(self):
        opened = self.project is not None

        for widget in (
            self.new_object_button,
            self.duplicate_object_button,
            self.delete_object_button,
            self.import_button,
            self.refresh_button,
            self.validate_button,
        ):
            widget.setEnabled(opened)

    # ---------------------------------------------------------
    # Objects
    # ---------------------------------------------------------

    def refresh_objects(self):
        self.object_list.clear()

        if not self.project:
            return

        for path in self.project.list_objects():
            item = QTreeWidgetItem([path.stem])
            item.setData(0, Qt.UserRole, str(path))
            item.setIcon(0, self.style().standardIcon(
                self.style().StandardPixmap.SP_FileIcon
            ))
            self.object_list.addTopLevelItem(item)

    def create_object(self):
        if not self.project:
            return

        name, accepted = QInputDialog.getText(
            self,
            "New Object",
            "Object Name:",
            QLineEdit.Normal,
            "NewObject",
        )

        if not accepted:
            return

        try:
            path = self.project.create_object(name)
        except Exception as error:
            QMessageBox.warning(self, "Object Error", str(error))
            return

        self.refresh_objects()
        self.select_object_by_path(path)

        self.statusBar().showMessage(
            f"Created object: {path.stem}",
            3000,
        )

    def duplicate_object(self):
        if not self.project or not self.current_object_path:
            return

        base_name = f"{self.current_object['name']}_Copy"

        name, accepted = QInputDialog.getText(
            self,
            "Duplicate Object",
            "New Object Name:",
            QLineEdit.Normal,
            base_name,
        )

        if not accepted:
            return

        try:
            data = json.loads(json.dumps(self.current_object))
            data["id"] = __import__("uuid").uuid4().__str__()
            data["name"] = safe_name(name)

            destination = (
                self.project.object_directory()
                / f"{data['name']}.svo"
            )

            if destination.exists():
                raise FileExistsError(
                    "An object with that name already exists."
                )

            self.project.save_object(destination, data)

        except Exception as error:
            QMessageBox.warning(self, "Duplicate Error", str(error))
            return

        self.refresh_objects()
        self.select_object_by_path(destination)

    def rename_object(self):
        if not self.project or not self.current_object_path:
            return

        name, accepted = QInputDialog.getText(
            self,
            "Rename Object",
            "New Object Name:",
            QLineEdit.Normal,
            self.current_object["name"],
        )

        if not accepted:
            return

        try:
            new_path = self.project.rename_object(
                self.current_object_path,
                name,
            )
        except Exception as error:
            QMessageBox.warning(self, "Rename Error", str(error))
            return

        self.current_object_path = new_path
        self.current_object = self.project.load_object(new_path)

        self.refresh_objects()
        self.select_object_by_path(new_path)

    def delete_object(self):
        if not self.project or not self.current_object_path:
            return

        answer = QMessageBox.question(
            self,
            "Delete Object",
            f"Delete '{self.current_object['name']}'?\n\n"
            "This cannot be undone.",
            QMessageBox.Yes | QMessageBox.No,
            QMessageBox.No,
        )

        if answer != QMessageBox.Yes:
            return

        try:
            self.project.delete_object(self.current_object_path)
        except Exception as error:
            QMessageBox.critical(self, "Delete Error", str(error))
            return

        self.current_object_path = None
        self.current_object = None

        self.refresh_objects()
        self.clear_editor()

        self.statusBar().showMessage("Object deleted.", 3000)

    def select_object_by_path(self, path: Path):
        for index in range(self.object_list.topLevelItemCount()):
            item = self.object_list.topLevelItem(index)

            if Path(item.data(0, Qt.UserRole)) == path:
                self.object_list.setCurrentItem(item)
                return

    def select_object(self):
        if not self.project:
            return

        selected = self.object_list.selectedItems()

        if not selected:
            return

        if self.modified and self.current_object_path:
            answer = QMessageBox.question(
                self,
                "Unsaved Object",
                "Save changes to the current object?",
                QMessageBox.Save | QMessageBox.Discard | QMessageBox.Cancel,
                QMessageBox.Save,
            )

            if answer == QMessageBox.Cancel:
                self.select_object_by_path(self.current_object_path)
                return

            if answer == QMessageBox.Save:
                if not self.save_object():
                    self.select_object_by_path(self.current_object_path)
                    return

        path = Path(selected[0].data(0, Qt.UserRole))

        try:
            self.current_object = self.project.load_object(path)
            self.current_object_path = path
            self.modified = False
            self.populate_editor()
        except Exception as error:
            QMessageBox.critical(
                self,
                "Object Loading Error",
                str(error),
            )

    def clear_editor(self):
        self.loading = True

        self.name_edit.clear()
        self.sprite_combo.clear()
        self.custom_table.setRowCount(0)

        self.preview_label.setText("Select an object")
        self.preview_label.setPixmap(QPixmap())
        self.preview_info.clear()

        self.loading = False
        self.update_enabled_state()

    def populate_editor(self):
        if not self.current_object:
            return

        self.loading = True

        data = self.current_object
        props = data["properties"]

        self.name_edit.setText(data["name"])

        self.width_spin.setValue(int(props["width"]))
        self.height_spin.setValue(int(props["height"]))
        self.origin_x_spin.setValue(int(props["origin_x"]))
        self.origin_y_spin.setValue(int(props["origin_y"]))
        self.depth_spin.setValue(int(props["depth"]))

        self.visible_check.setChecked(bool(props["visible"]))
        self.solid_check.setChecked(bool(props["solid"]))
        self.collision_check.setChecked(
            bool(props["collision_enabled"])
        )

        index = self.collision_shape.findText(
            props["collision_shape"]
        )

        if index >= 0:
            self.collision_shape.setCurrentIndex(index)

        self.populate_sprite_combo(data.get("sprite", ""))
        self.populate_custom_properties()
        self.update_object_preview()

        self.loading = False
        self.update_enabled_state()

    def populate_sprite_combo(self, selected_sprite: str):
        self.sprite_combo.clear()
        self.sprite_combo.addItem("(No Sprite)", "")

        if self.project:
            for path in self.project.list_assets("Sprite"):
                relative = self.project.relative_path(path)
                self.sprite_combo.addItem(path.name, relative)

        index = self.sprite_combo.findData(selected_sprite)

        if index >= 0:
            self.sprite_combo.setCurrentIndex(index)

    def object_changed(self, *args):
        if self.loading or not self.current_object:
            return

        self.modified = True

        self.current_object["name"] = safe_name(
            self.name_edit.text()
        )

        props = self.current_object["properties"]

        props["width"] = self.width_spin.value()
        props["height"] = self.height_spin.value()
        props["origin_x"] = self.origin_x_spin.value()
        props["origin_y"] = self.origin_y_spin.value()
        props["depth"] = self.depth_spin.value()

        props["visible"] = self.visible_check.isChecked()
        props["solid"] = self.solid_check.isChecked()
        props["collision_enabled"] = (
            self.collision_check.isChecked()
        )
        props["collision_shape"] = (
            self.collision_shape.currentText()
        )

        self.update_object_preview()
        self.update_window_title()

    def sprite_changed(self, index: int):
        if self.loading or not self.current_object:
            return

        self.current_object["sprite"] = (
            self.sprite_combo.currentData() or ""
        )

        self.modified = True
        self.update_object_preview()
        self.update_window_title()

    def update_window_title(self):
        if not self.project:
            return

        marker = " *" if self.modified else ""

        name = (
            self.current_object.get("name", "")
            if self.current_object else ""
        )

        self.setWindowTitle(
            f"Sao Object Editor - {self.project.name}"
            f" - {name}{marker}"
        )

    def update_object_preview(self):
        if not self.current_object or not self.project:
            return

        sprite = self.current_object.get("sprite", "")

        if not sprite:
            self.preview_label.setPixmap(QPixmap())
            self.preview_label.setText("No Sprite Assigned")
            self.preview_info.setText(
                f"{self.width_spin.value()} x "
                f"{self.height_spin.value()} pixels"
            )
            return

        try:
            path = self.project.resolve_path(sprite)
            pixmap = QPixmap(str(path))

            if pixmap.isNull():
                raise ValueError("Unable to load image.")

            scaled = pixmap.scaled(
                self.preview_label.size(),
                Qt.KeepAspectRatio,
                Qt.SmoothTransformation,
            )

            self.preview_label.setPixmap(scaled)
            self.preview_label.setText("")

            self.preview_info.setText(
                f"{pixmap.width()} x {pixmap.height()} pixels"
            )

        except Exception as error:
            self.preview_label.setPixmap(QPixmap())
            self.preview_label.setText("Preview unavailable")
            self.preview_info.setText(str(error))

    # ---------------------------------------------------------
    # Custom properties
    # ---------------------------------------------------------

    def populate_custom_properties(self):
        self.custom_table.setRowCount(0)

        if not self.current_object:
            return

        custom = self.current_object.get(
            "custom_properties", {}
        )

        for name, value in custom.items():
            row = self.custom_table.rowCount()
            self.custom_table.insertRow(row)

            if isinstance(value, bool):
                value_type = "Boolean"
            elif isinstance(value, int):
                value_type = "Integer"
            elif isinstance(value, float):
                value_type = "Number"
            else:
                value_type = "String"

            self.custom_table.setItem(
                row, 0, QTableWidgetItem(str(name))
            )
            self.custom_table.setItem(
                row, 1, QTableWidgetItem(value_type)
            )
            self.custom_table.setItem(
                row, 2, QTableWidgetItem(str(value))
            )

    def add_custom_property(self):
        if not self.current_object:
            return

        name, accepted = QInputDialog.getText(
            self,
            "Add Property",
            "Property Name:",
        )

        if not accepted:
            return

        name = name.strip()

        if not name:
            return

        custom = self.current_object["custom_properties"]

        if name in custom:
            QMessageBox.warning(
                self,
                "Property Exists",
                "A property with that name already exists.",
            )
            return

        value, accepted = QInputDialog.getText(
            self,
            "Add Property",
            "Initial Value:",
        )

        if not accepted:
            return

        custom[name] = value
        self.modified = True
        self.populate_custom_properties()
        self.update_window_title()

    def remove_custom_property(self):
        if not self.current_object:
            return

        row = self.custom_table.currentRow()

        if row < 0:
            return

        name_item = self.custom_table.item(row, 0)

        if not name_item:
            return

        name = name_item.text()

        self.current_object["custom_properties"].pop(
            name, None
        )

        self.modified = True
        self.populate_custom_properties()
        self.update_window_title()

    def read_custom_properties(self):
        if not self.current_object:
            return

        result = {}

        for row in range(self.custom_table.rowCount()):
            name_item = self.custom_table.item(row, 0)
            type_item = self.custom_table.item(row, 1)
            value_item = self.custom_table.item(row, 2)

            if not name_item or not value_item:
                continue

            name = name_item.text().strip()
            value = value_item.text()

            value_type = (
                type_item.text()
                if type_item else "String"
            )

            try:
                if value_type == "Integer":
                    value = int(value)
                elif value_type == "Number":
                    value = float(value)
                elif value_type == "Boolean":
                    value = value.lower() in (
                        "true", "1", "yes"
                    )
            except ValueError:
                pass

            if name:
                result[name] = value

        self.current_object["custom_properties"] = result

    # ---------------------------------------------------------
    # Asset management
    # ---------------------------------------------------------

    def refresh_assets(self):
        self.asset_tree.clear()

        if not self.project:
            return

        for asset_type in ("Sprite", "Background", "Sound"):
            category = QTreeWidgetItem([asset_type])
            category.setExpanded(True)
            category.setData(0, Qt.UserRole, asset_type)
            self.asset_tree.addTopLevelItem(category)

            for path in self.project.list_assets(asset_type):
                item = QTreeWidgetItem([path.name])
                item.setData(0, Qt.UserRole, str(path))
                item.setData(0, Qt.UserRole + 1, asset_type)

                category.addChild(item)

    def import_assets(self):
        if not self.project:
            return

        paths, _ = QFileDialog.getOpenFileNames(
            self,
            "Import Assets",
            "",
            "Supported Assets (*.png *.bmp *.gif *.wav *.mp3 *.ogg);;"
            "Images (*.png *.bmp *.gif);;"
            "Audio (*.wav *.mp3 *.ogg);;"
            "All Files (*.*)",
        )

        if not paths:
            return

        imported = []
        failures = []

        for source in paths:
            suffix = Path(source).suffix.lower()

            if suffix in (".png", ".bmp", ".gif"):
                asset_type = "Sprite"
            elif suffix in (".wav", ".mp3", ".ogg"):
                asset_type = "Sound"
            else:
                failures.append(
                    f"{Path(source).name}: unsupported file type"
                )
                continue

            try:
                destination = self.project.import_asset(
                    source,
                    asset_type,
                )
                imported.append(destination.name)
            except Exception as error:
                failures.append(
                    f"{Path(source).name}: {error}"
                )

        self.refresh_assets()
        self.populate_sprite_combo(
            self.current_object.get("sprite", "")
            if self.current_object else ""
        )

        message = f"Imported {len(imported)} asset(s)."

        if failures:
            message += "\n\nSome files could not be imported:\n"
            message += "\n".join(failures)

        QMessageBox.information(
            self,
            "Asset Import",
            message,
        )

        self.statusBar().showMessage(
            f"Imported {len(imported)} asset(s).",
            4000,
        )

    def selected_asset_path(self) -> Path | None:
        if not self.project:
            return None

        selected = self.asset_tree.selectedItems()

        if not selected:
            return None

        item = selected[0]
        path_value = item.data(0, Qt.UserRole)

        if not path_value:
            return None

        path = Path(path_value)

        if not path.is_file():
            return None

        return path

    def select_asset(self):
        if not self.project:
            return

        path = self.selected_asset_path()

        if not path:
            self.resource_name.setText("None")
            self.resource_type.clear()
            self.resource_path.clear()
            self.asset_detail_label.setText(
                "Select an asset in the Asset Explorer."
            )
            self.asset_preview.setPixmap(QPixmap())
            self.asset_preview.setText("No preview")
            return

        selected = self.asset_tree.selectedItems()[0]
        asset_type = selected.data(0, Qt.UserRole + 1)

        relative = self.project.relative_path(path)

        self.resource_name.setText(path.name)
        self.resource_type.setText(asset_type or "")
        self.resource_path.setText(relative)

        self.asset_detail_label.setText(
            f"{path.name}\n"
            f"Type: {asset_type}\n"
            f"Location: {relative}\n"
            f"Size: {path.stat().st_size:,} bytes"
        )

        if asset_type in ("Sprite", "Background"):
            pixmap = QPixmap(str(path))

            if pixmap.isNull():
                self.asset_preview.setText("Image preview unavailable")
            else:
                self.asset_preview.setText("")
                self.asset_preview.setPixmap(
                    pixmap.scaled(
                        self.asset_preview.size(),
                        Qt.KeepAspectRatio,
                        Qt.SmoothTransformation,
                    )
                )
        else:
            self.asset_preview.setPixmap(QPixmap())
            self.asset_preview.setText(
                "Sound Asset\n\n"
                f"{path.name}\n\n"
                "Use Play Sound to preview this audio file."
            )

    def assign_selected_asset(self):
        if not self.project or not self.current_object:
            QMessageBox.information(
                self,
                "Select Object",
                "Select an object before assigning a sprite.",
            )
            return

        path = self.selected_asset_path()

        if not path:
            return

        selected = self.asset_tree.selectedItems()[0]
        asset_type = selected.data(0, Qt.UserRole + 1)

        if asset_type != "Sprite":
            QMessageBox.warning(
                self,
                "Invalid Asset",
                "Only Sprite assets can be assigned to objects.",
            )
            return

        relative = self.project.relative_path(path)

        self.current_object["sprite"] = relative
        self.populate_sprite_combo(relative)

        self.modified = True
        self.update_object_preview()
        self.update_window_title()

        self.statusBar().showMessage(
            f"Assigned sprite: {path.name}",
            3000,
        )

    def open_selected_asset_location(self):
        path = self.selected_asset_path()

        if not path:
            return

        import os
        import subprocess

        try:
            if sys.platform == "win32":
                subprocess.Popen(["explorer", "/select,", str(path)])
            else:
                import webbrowser
                webbrowser.open(path.parent.as_uri())
        except Exception as error:
            QMessageBox.warning(
                self,
                "Open Location",
                str(error),
            )

    # ---------------------------------------------------------
    # Save and validation
    # ---------------------------------------------------------

    def save_object(self):
        if not self.project or not self.current_object:
            return False

        try:
            self.read_custom_properties()

            new_name = safe_name(self.name_edit.text())
            old_path = self.current_object_path
            new_path = old_path.parent / f"{new_name}.svo"

            if new_path != old_path and new_path.exists():
                QMessageBox.warning(
                    self,
                    "Save Error",
                    "An object with that name already exists.",
                )
                return False

            self.current_object["name"] = new_name

            if new_path != old_path:
                old_path.rename(new_path)
                self.current_object_path = new_path

            self.project.save_object(
                self.current_object_path,
                self.current_object,
            )

            self.modified = False
            self.refresh_objects()
            self.select_object_by_path(self.current_object_path)
            self.update_window_title()

            self.statusBar().showMessage(
                "Object saved successfully.",
                3000,
            )

            return True

        except Exception as error:
            QMessageBox.critical(
                self,
                "Save Error",
                str(error),
            )
            return False

    def validate_project(self):
        if not self.project:
            return

        errors = self.project.validate()

        if not errors:
            QMessageBox.information(
                self,
                "Project Validation",
                "Project validation successful.\n\n"
                "No object or asset errors were found.",
            )
            return

        QMessageBox.warning(
            self,
            "Project Validation",
            "The following issues were found:\n\n"
            + "\n".join(f"• {error}" for error in errors),
        )

    # ---------------------------------------------------------
    # Other
    # ---------------------------------------------------------

    def show_about(self):
        QMessageBox.about(
            self,
            "About Sao Object Editor",
            "<h2>Sao Object Editor</h2>"
            "<p>Part of Sao Visual.</p>"
            "<p>Milestone M2</p>"
            "<p>Developed by Neptune-Sao Corporation.</p>",
        )

    def closeEvent(self, event):
        if self.modified and self.current_object:
            answer = QMessageBox.question(
                self,
                "Unsaved Changes",
                "Save changes to the current object before exiting?",
                QMessageBox.Save
                | QMessageBox.Discard
                | QMessageBox.Cancel,
                QMessageBox.Save,
            )

            if answer == QMessageBox.Cancel:
                event.ignore()
                return

            if answer == QMessageBox.Save:
                if not self.save_object():
                    event.ignore()
                    return

        event.accept()

    def resizeEvent(self, event):
        super().resizeEvent(event)
        self.update_object_preview()

        if self.selected_asset_path():
            self.select_asset()

    def play_selected_audio(self):
        path = self.selected_asset_path()

        if not path:
            return

        selected = self.asset_tree.selectedItems()[0]
        asset_type = selected.data(0, Qt.UserRole + 1)

        if asset_type != "Sound":
            return

        self.audio_player.setSource(QUrl.fromLocalFile(str(path)))
        self.audio_player.play()


def stop_audio(self):
    self.audio_player.stop()


def main():
    app = QApplication(sys.argv)
    app.setStyle("Fusion")
    app.setStyleSheet(STYLE)

    app.setFont(QFont("Tahoma", 9))

    project_file = None

    if len(sys.argv) > 1:
        project_file = sys.argv[1]

    window = ObjectEditor(project_file)
    window.show()

    sys.exit(app.exec())


if __name__ == "__main__":
    main()

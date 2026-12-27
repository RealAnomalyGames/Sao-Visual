import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))

from PySide6.QtCore import Qt
from PySide6.QtGui import QAction, QFont
from PySide6.QtWidgets import (
    QApplication, QMainWindow, QWidget, QVBoxLayout,
    QHBoxLayout, QPushButton, QLabel, QListWidget,
    QFileDialog, QMessageBox, QInputDialog, QDialog,
    QFormLayout, QLineEdit, QSpinBox, QTextEdit,
    QDialogButtonBox, QGroupBox
)

from core.project import SaoProject
from core.validation import validate_project


class PropertiesDialog(QDialog):
    def __init__(self, project, parent=None):
        super().__init__(parent)

        self.project = project

        self.setWindowTitle("Game Properties")
        self.setMinimumWidth(420)

        layout = QVBoxLayout(self)
        form = QFormLayout()

        self.name = QLineEdit(project.config["game"]["name"])
        self.description = QTextEdit(
            project.config["game"].get("description", "")
        )
        self.description.setMaximumHeight(75)

        self.author = QLineEdit(project.config["game"].get("author", ""))
        self.version = QLineEdit(project.config["game"].get("version", "1.0.0"))

        resolution = project.config["resolution"]

        self.width = QSpinBox()
        self.width.setRange(1, 10000)
        self.width.setValue(resolution["grid_width"])

        self.height = QSpinBox()
        self.height.setRange(1, 10000)
        self.height.setValue(resolution["grid_height"])

        self.steps = QSpinBox()
        self.steps.setRange(1, 1000)
        self.steps.setValue(
            project.config["settings"]["steps_per_second"]
        )

        form.addRow("Game Name:", self.name)
        form.addRow("Description:", self.description)
        form.addRow("Author:", self.author)
        form.addRow("Version:", self.version)
        form.addRow("Grid Width:", self.width)
        form.addRow("Grid Height:", self.height)
        form.addRow("Steps Per Second:", self.steps)

        layout.addLayout(form)

        pixel_label = QLabel()
        pixel_label.setAlignment(Qt.AlignmentFlag.AlignCenter)

        def update_resolution():
            pixel_label.setText(
                f"Actual Resolution: "
                f"{self.width.value() * 20} × "
                f"{self.height.value() * 20} pixels"
            )

        self.width.valueChanged.connect(update_resolution)
        self.height.valueChanged.connect(update_resolution)
        update_resolution()

        layout.addWidget(pixel_label)

        buttons = QDialogButtonBox(
            QDialogButtonBox.StandardButton.Save |
            QDialogButtonBox.StandardButton.Cancel
        )

        buttons.accepted.connect(self.accept)
        buttons.rejected.connect(self.reject)

        layout.addWidget(buttons)

    def apply_changes(self):
        self.project.set_game_info(
            name=self.name.text().strip(),
            description=self.description.toPlainText(),
            author=self.author.text().strip(),
            version=self.version.text().strip()
        )

        self.project.set_resolution(
            self.width.value(),
            self.height.value()
        )

        self.project.set_steps_per_second(self.steps.value())
        self.project.save()


class ProjectManager(QMainWindow):
    def __init__(self):
        super().__init__()

        self.project = None
        self.recent_projects = []

        self.setWindowTitle("Sao Visual - Project Manager")
        self.setMinimumSize(850, 570)

        self.create_menus()
        self.create_interface()

        self.statusBar().showMessage("Ready")

    def create_menus(self):
        file_menu = self.menuBar().addMenu("&File")

        new_action = QAction("&New Project", self)
        new_action.setShortcut("Ctrl+N")
        new_action.triggered.connect(self.new_project)

        open_action = QAction("&Open Project", self)
        open_action.setShortcut("Ctrl+O")
        open_action.triggered.connect(self.open_project)

        properties_action = QAction("Game &Properties", self)
        properties_action.triggered.connect(self.edit_properties)

        exit_action = QAction("E&xit", self)
        exit_action.triggered.connect(self.close)

        file_menu.addAction(new_action)
        file_menu.addAction(open_action)
        file_menu.addSeparator()
        file_menu.addAction(properties_action)
        file_menu.addSeparator()
        file_menu.addAction(exit_action)

        help_menu = self.menuBar().addMenu("&Help")

        about_action = QAction("&About Sao Visual", self)
        about_action.triggered.connect(self.about)

        help_menu.addAction(about_action)

    def create_interface(self):
        central = QWidget()
        self.setCentralWidget(central)

        layout = QVBoxLayout(central)

        heading = QLabel("Sao Visual Project Manager")
        heading.setFont(QFont("Tahoma", 17, QFont.Weight.Bold))

        subtitle = QLabel(
            "Create, open, and manage your Sao Visual game projects."
        )

        layout.addWidget(heading)
        layout.addWidget(subtitle)

        layout.addSpacing(15)

        content = QHBoxLayout()

        left_group = QGroupBox("Project")
        left_layout = QVBoxLayout(left_group)

        self.project_name = QLabel("No project open")
        self.project_name.setWordWrap(True)

        self.project_path = QLabel("")
        self.project_path.setWordWrap(True)

        self.project_info = QLabel(
            "Create a new project or open an existing project."
        )
        self.project_info.setWordWrap(True)

        left_layout.addWidget(QLabel("Name:"))
        left_layout.addWidget(self.project_name)
        left_layout.addWidget(QLabel("Location:"))
        left_layout.addWidget(self.project_path)
        left_layout.addWidget(QLabel("Information:"))
        left_layout.addWidget(self.project_info)
        left_layout.addStretch()

        right_group = QGroupBox("Project Actions")
        right_layout = QVBoxLayout(right_group)

        self.new_button = QPushButton("New Project")
        self.open_button = QPushButton("Open Project")
        self.properties_button = QPushButton("Game Properties")
        self.validate_button = QPushButton("Validate Project")

        self.recent_list = QListWidget()
        self.recent_list.itemDoubleClicked.connect(
            self.open_recent_project
        )

        self.new_button.clicked.connect(self.new_project)
        self.open_button.clicked.connect(self.open_project)
        self.properties_button.clicked.connect(self.edit_properties)
        self.validate_button.clicked.connect(self.validate_current)

        right_layout.addWidget(self.new_button)
        right_layout.addWidget(self.open_button)
        right_layout.addWidget(self.properties_button)
        right_layout.addWidget(self.validate_button)
        right_layout.addSpacing(10)
        right_layout.addWidget(QLabel("Recent Projects:"))
        right_layout.addWidget(self.recent_list)

        content.addWidget(left_group, 2)
        content.addWidget(right_group, 1)

        layout.addLayout(content)

        self.update_actions()

    def update_actions(self):
        enabled = self.project is not None

        self.properties_button.setEnabled(enabled)
        self.validate_button.setEnabled(enabled)

    def set_project(self, project):
        self.project = project

        self.project_name.setText(project.name)
        self.project_path.setText(str(project.path))

        width, height = project.resolution

        self.project_info.setText(
            f"Resolution: {width} × {height} pixels\n"
            f"Steps per second: "
            f"{project.config['settings']['steps_per_second']}\n"
            f"Version: {project.config['game']['version']}"
        )

        if str(project.path) not in self.recent_projects:
            self.recent_projects.insert(0, str(project.path))

        self.recent_projects = self.recent_projects[:10]
        self.recent_list.clear()
        self.recent_list.addItems(self.recent_projects)

        self.setWindowTitle(
            f"Sao Visual - {project.name}"
        )

        self.statusBar().showMessage("Project opened successfully")
        self.update_actions()

    def new_project(self):
        name, accepted = QInputDialog.getText(
            self,
            "New Project",
            "Project Name:"
        )

        if not accepted or not name.strip():
            return

        path = QFileDialog.getExistingDirectory(
            self,
            "Select Project Location"
        )

        if not path:
            return

        try:
            project_path = Path(path) / name.strip()

            project = SaoProject.create(
                project_path,
                name.strip()
            )

            self.set_project(project)

            QMessageBox.information(
                self,
                "Sao Visual",
                "Project created successfully!"
            )

        except Exception as exc:
            QMessageBox.critical(
                self,
                "Project Creation Error",
                str(exc)
            )

    def open_project(self):
        path, _ = QFileDialog.getOpenFileName(
            self,
            "Open Sao Visual Project",
            "",
            "Sao Visual Projects (project.json);;All Files (*)"
        )

        if not path:
            path = QFileDialog.getExistingDirectory(
                self,
                "Select Sao Visual Project Folder"
            )

        if not path:
            return

        candidate = Path(path)

        if candidate.is_file():
            candidate = candidate.parent

        self.load_project(candidate)

    def load_project(self, path):
        try:
            project = SaoProject.open(path)
            self.set_project(project)

        except Exception as exc:
            QMessageBox.critical(
                self,
                "Project Opening Error",
                str(exc)
            )

    def open_recent_project(self, item):
        self.load_project(item.text())

    def edit_properties(self):
        if not self.project:
            return

        dialog = PropertiesDialog(self.project, self)

        if dialog.exec() == QDialog.DialogCode.Accepted:
            try:
                dialog.apply_changes()
                self.set_project(self.project)

                QMessageBox.information(
                    self,
                    "Sao Visual",
                    "Game properties saved successfully."
                )

            except Exception as exc:
                QMessageBox.critical(
                    self,
                    "Save Error",
                    str(exc)
                )

    def validate_current(self):
        if not self.project:
            return

        valid, errors, warnings = validate_project(
            self.project.path
        )

        message = []

        if valid:
            message.append("Project validation successful.")
        else:
            message.append("Project validation failed.")

        if errors:
            message.append("\nErrors:\n" + "\n".join(errors))

        if warnings:
            message.append("\nWarnings:\n" + "\n".join(warnings))

        QMessageBox.information(
            self,
            "Project Validation",
            "\n".join(message)
        )

    def about(self):
        QMessageBox.about(
            self,
            "About Sao Visual",
            "Sao Visual Project Manager\n\n"
            "A game development framework by "
            "Neptune-Sao Corporation."
        )


def main():
    app = QApplication(sys.argv)
    app.setApplicationName("Sao Visual Project Manager")
    app.setOrganizationName("Neptune-Sao Corporation")
    app.setStyle("Fusion")

    window = ProjectManager()
    window.show()

    sys.exit(app.exec())


if __name__ == "__main__":
    main()

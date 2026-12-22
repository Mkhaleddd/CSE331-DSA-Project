#include "main_window.h"
#include "graph_widget.h"
#include "xml_helpers.h"

#include "../network/relations.h"
#include "../network/suggestions.h"
#include "../xml/xml_checker.h"
#include "../xml/xml_to_json.h"

#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSplitter>
#include <QStatusBar>
#include <QStyle>
#include <QTabWidget>
#include <QTableWidget>
#include <QTextBlock>
#include <QTextCursor>
#include <QTimer>
#include <QToolBar>
#include <QVBoxLayout>
#include <QWidget>

#include <exception>
#include <vector>

namespace gui {

namespace {

int parseNumericId(const std::string& id) {
    if (id.empty() || id.size() > 9 || (id.size() > 1 && id[0] == '0')) {
        throw std::runtime_error("Mutual followers requires numeric IDs without leading zeros (max 9 digits).");
    }
    for (char c : id) {
        if (c < '0' || c > '9') {
            throw std::runtime_error("Mutual followers requires numeric IDs.");
        }
    }
    return std::stoi(id);
}

QFont monospaceFont() {
    QFont font("Consolas", 10);
    font.setStyleHint(QFont::Monospace);
    return font;
}

} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent) {
    setWindowTitle("XML Editor — Social Network Analyzer");
    resize(1280, 800);

    setupUi();
    setupMenusAndToolbar();
    applyStyleSheet();

    statusBar()->showMessage("Ready. Open an XML file or click 'Open Sample' to get started.");
}

void MainWindow::setupUi() {
    auto* central = new QWidget(this);
    auto* rootLayout = new QVBoxLayout(central);
    rootLayout->setContentsMargins(10, 10, 10, 8);
    rootLayout->setSpacing(8);

    auto* splitter = new QSplitter(Qt::Horizontal, central);

    // ================= LEFT PANE: XML INPUT EDITOR =================
    auto* leftPane = new QWidget(splitter);
    auto* leftLayout = new QVBoxLayout(leftPane);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(6);

    auto* inputHeader = new QHBoxLayout();
    auto* inputTitle = new QLabel("XML Input", leftPane);
    inputTitle->setObjectName("sectionTitle");
    m_inputStatsLabel = new QLabel("Lines: 1 | Chars: 0", leftPane);
    m_inputStatsLabel->setObjectName("mutedLabel");
    inputHeader->addWidget(inputTitle);
    inputHeader->addStretch();
    inputHeader->addWidget(m_inputStatsLabel);
    leftLayout->addLayout(inputHeader);

    m_inputEditor = new QPlainTextEdit(leftPane);
    m_inputEditor->setFont(monospaceFont());
    m_inputEditor->setPlaceholderText("Paste or open a social-network XML file here...");
    m_inputEditor->setLineWrapMode(QPlainTextEdit::NoWrap);
    connect(m_inputEditor, &QPlainTextEdit::cursorPositionChanged,
            this, &MainWindow::onInputCursorChanged);
    connect(m_inputEditor, &QPlainTextEdit::textChanged,
            this, &MainWindow::onInputCursorChanged);
    leftLayout->addWidget(m_inputEditor, 1);

    auto* quickActionRow = new QHBoxLayout();
    auto* verifyBtn = new QPushButton("Verify", leftPane);
    auto* fixBtn = new QPushButton("Verify && Fix", leftPane);
    auto* formatBtn = new QPushButton("Format", leftPane);
    auto* minifyBtn = new QPushButton("Minify", leftPane);
    auto* jsonBtn = new QPushButton("To JSON", leftPane);
    auto* compressBtn = new QPushButton("Compress", leftPane);
    auto* decompressBtn = new QPushButton("Decompress", leftPane);

    connect(verifyBtn, &QPushButton::clicked, this, &MainWindow::onVerifyXml);
    connect(fixBtn, &QPushButton::clicked, this, &MainWindow::onVerifyAndFixXml);
    connect(formatBtn, &QPushButton::clicked, this, &MainWindow::onFormatXml);
    connect(minifyBtn, &QPushButton::clicked, this, &MainWindow::onMinifyXml);
    connect(jsonBtn, &QPushButton::clicked, this, &MainWindow::onXmlToJson);
    connect(compressBtn, &QPushButton::clicked, this, &MainWindow::onCompressXml);
    connect(decompressBtn, &QPushButton::clicked, this, &MainWindow::onDecompressXml);

    quickActionRow->addWidget(verifyBtn);
    quickActionRow->addWidget(fixBtn);
    quickActionRow->addWidget(formatBtn);
    quickActionRow->addWidget(minifyBtn);
    quickActionRow->addWidget(jsonBtn);
    quickActionRow->addWidget(compressBtn);
    quickActionRow->addWidget(decompressBtn);
    leftLayout->addLayout(quickActionRow);

    // ================= RIGHT PANE: TABBED OUTPUT / GRAPH / ANALYSIS =================
    m_rightTabs = new QTabWidget(splitter);

    // --- Tab 1: Output & Diagnostics ---
    auto* outputTab = new QWidget(m_rightTabs);
    outputTab->setObjectName("tabPage");
    auto* outputLayout = new QVBoxLayout(outputTab);
    outputLayout->setContentsMargins(8, 8, 8, 8);
    outputLayout->setSpacing(6);

    m_validationBanner = new QLabel("Validation status: Not checked yet", outputTab);
    m_validationBanner->setObjectName("bannerNeutral");
    m_validationBanner->setWordWrap(true);
    outputLayout->addWidget(m_validationBanner);

    m_errorList = new QListWidget(outputTab);
    m_errorList->setMaximumHeight(130);
    m_errorList->setVisible(false);
    connect(m_errorList, &QListWidget::itemClicked,
            this, &MainWindow::onErrorItemClicked);
    outputLayout->addWidget(m_errorList);

    auto* outputHeader = new QHBoxLayout();
    auto* outputTitle = new QLabel("Output Preview", outputTab);
    outputTitle->setObjectName("sectionTitle");
    auto* applyBtn = new QPushButton("Apply Output to Input", outputTab);
    auto* saveOutBtn = new QPushButton("Save Output As...", outputTab);
    connect(applyBtn, &QPushButton::clicked, this, &MainWindow::onApplyOutputToInput);
    connect(saveOutBtn, &QPushButton::clicked, this, &MainWindow::onSaveOutput);
    outputHeader->addWidget(outputTitle);
    outputHeader->addStretch();
    outputHeader->addWidget(applyBtn);
    outputHeader->addWidget(saveOutBtn);
    outputLayout->addLayout(outputHeader);

    m_outputViewer = new QPlainTextEdit(outputTab);
    m_outputViewer->setFont(monospaceFont());
    m_outputViewer->setReadOnly(true);
    m_outputViewer->setLineWrapMode(QPlainTextEdit::NoWrap);
    m_outputViewer->setPlaceholderText("Formatted XML, JSON, repaired XML, or compression summary will appear here...");
    outputLayout->addWidget(m_outputViewer, 1);

    m_rightTabs->addTab(outputTab, "Output && Validation");

    // --- Tab 2: Social Network Graph ---
    auto* graphTab = new QWidget(m_rightTabs);
    graphTab->setObjectName("tabPage");
    auto* graphLayout = new QVBoxLayout(graphTab);
    graphLayout->setContentsMargins(8, 8, 8, 8);
    graphLayout->setSpacing(6);

    auto* graphControls = new QHBoxLayout();
    auto* refreshGraphBtn = new QPushButton("Build / Refresh Graph", graphTab);
    auto* zoomInBtn = new QPushButton("Zoom +", graphTab);
    auto* zoomOutBtn = new QPushButton("Zoom -", graphTab);
    auto* resetViewBtn = new QPushButton("Fit View", graphTab);
    auto* exportImgBtn = new QPushButton("Export Image...", graphTab);
    m_graphSummaryLabel = new QLabel("Users: 0 | Edges: 0", graphTab);
    m_graphSummaryLabel->setObjectName("mutedLabel");

    graphControls->addWidget(refreshGraphBtn);
    graphControls->addWidget(zoomInBtn);
    graphControls->addWidget(zoomOutBtn);
    graphControls->addWidget(resetViewBtn);
    graphControls->addWidget(exportImgBtn);
    graphControls->addStretch();
    graphControls->addWidget(m_graphSummaryLabel);
    graphLayout->addLayout(graphControls);

    m_graphWidget = new GraphWidget(graphTab);
    graphLayout->addWidget(m_graphWidget, 1);

    auto* legendLabel = new QLabel(
        "Legend: Gold border = Most Influencer | Green border = Most Active | Hover any node for details | Scroll to zoom, drag to pan",
        graphTab);
    legendLabel->setObjectName("mutedLabel");
    graphLayout->addWidget(legendLabel);

    connect(refreshGraphBtn, &QPushButton::clicked, this, &MainWindow::onRefreshGraph);
    connect(zoomInBtn, &QPushButton::clicked, m_graphWidget, &GraphWidget::zoomInView);
    connect(zoomOutBtn, &QPushButton::clicked, m_graphWidget, &GraphWidget::zoomOutView);
    connect(resetViewBtn, &QPushButton::clicked, m_graphWidget, &GraphWidget::resetView);
    connect(exportImgBtn, &QPushButton::clicked, this, &MainWindow::onExportGraphImage);

    m_rightTabs->addTab(graphTab, "Social Graph");

    // --- Tab 3: Network Analysis & Post Search ---
    auto* analysisTab = new QWidget(m_rightTabs);
    analysisTab->setObjectName("tabPage");
    auto* analysisLayout = new QVBoxLayout(analysisTab);
    analysisLayout->setContentsMargins(8, 8, 8, 8);
    analysisLayout->setSpacing(10);

    // Highlights box
    auto* statsBox = new QGroupBox("Network Rankings", analysisTab);
    auto* statsGrid = new QGridLayout(statsBox);
    statsGrid->setHorizontalSpacing(12);
    statsGrid->setVerticalSpacing(8);

    auto* influencerBtn = new QPushButton("Most Influencer", statsBox);
    m_influencerLabel = new QLabel("—", statsBox);
    statsGrid->addWidget(influencerBtn, 0, 0);
    statsGrid->addWidget(m_influencerLabel, 0, 1);

    auto* activeBtn = new QPushButton("Most Active User", statsBox);
    m_activeLabel = new QLabel("—", statsBox);
    statsGrid->addWidget(activeBtn, 1, 0);
    statsGrid->addWidget(m_activeLabel, 1, 1);

    statsGrid->setColumnStretch(1, 1);

    connect(influencerBtn, &QPushButton::clicked, this, &MainWindow::onShowMostInfluencer);
    connect(activeBtn, &QPushButton::clicked, this, &MainWindow::onShowMostActive);
    analysisLayout->addWidget(statsBox);

    // Relationships box (Mutual & Suggest)
    auto* relBox = new QGroupBox("Mutual Followers && User Suggestions", analysisTab);
    auto* relLayout = new QVBoxLayout(relBox);
    relLayout->setSpacing(8);

    auto* relGrid = new QGridLayout();
    relGrid->setHorizontalSpacing(8);
    relGrid->setVerticalSpacing(8);

    m_mutualIdsInput = new QLineEdit(relBox);
    m_mutualIdsInput->setPlaceholderText("Comma-separated user IDs (e.g., 2,3)");
    auto* mutualBtn = new QPushButton("Find Mutual Followers", relBox);
    relGrid->addWidget(new QLabel("User IDs:", relBox), 0, 0);
    relGrid->addWidget(m_mutualIdsInput, 0, 1);
    relGrid->addWidget(mutualBtn, 0, 2);

    m_suggestIdInput = new QLineEdit(relBox);
    m_suggestIdInput->setPlaceholderText("User ID (e.g., 1)");
    auto* suggestBtn = new QPushButton("Suggest Connections", relBox);
    relGrid->addWidget(new QLabel("User ID:", relBox), 1, 0);
    relGrid->addWidget(m_suggestIdInput, 1, 1);
    relGrid->addWidget(suggestBtn, 1, 2);

    relGrid->setColumnStretch(1, 1);
    relLayout->addLayout(relGrid);

    m_analysisResultsTable = new QTableWidget(0, 4, relBox);
    m_analysisResultsTable->setHorizontalHeaderLabels({"ID", "Name", "Followers", "Following"});
    m_analysisResultsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_analysisResultsTable->verticalHeader()->setVisible(false);
    m_analysisResultsTable->setAlternatingRowColors(true);
    m_analysisResultsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_analysisResultsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_analysisResultsTable->setMaximumHeight(170);
    relLayout->addWidget(m_analysisResultsTable);

    connect(mutualBtn, &QPushButton::clicked, this, &MainWindow::onFindMutualFollowers);
    connect(suggestBtn, &QPushButton::clicked, this, &MainWindow::onSuggestUsers);
    analysisLayout->addWidget(relBox);

    // Post Search box
    auto* searchBox = new QGroupBox("Post Search (by Word or Topic)", analysisTab);
    auto* searchLayout = new QVBoxLayout(searchBox);

    auto* searchRow = new QHBoxLayout();
    m_searchModeCombo = new QComboBox(searchBox);
    m_searchModeCombo->setMinimumWidth(115);
    m_searchModeCombo->addItem("By Word", "word");
    m_searchModeCombo->addItem("By Topic", "topic");
    m_searchQueryInput = new QLineEdit(searchBox);
    m_searchQueryInput->setPlaceholderText("Enter keyword or topic (e.g., economy, solar_energy)");
    auto* searchBtn = new QPushButton("Search Posts", searchBox);
    searchRow->addWidget(m_searchModeCombo);
    searchRow->addWidget(m_searchQueryInput, 1);
    searchRow->addWidget(searchBtn);
    searchLayout->addLayout(searchRow);

    m_searchResultsList = new QListWidget(searchBox);
    m_searchResultsList->setWordWrap(true);
    searchLayout->addWidget(m_searchResultsList, 1);

    connect(searchBtn, &QPushButton::clicked, this, &MainWindow::onSearchPosts);
    connect(m_searchQueryInput, &QLineEdit::returnPressed, this, &MainWindow::onSearchPosts);
    analysisLayout->addWidget(searchBox, 1);

    m_rightTabs->addTab(analysisTab, "Network Analysis");

    splitter->addWidget(leftPane);
    splitter->addWidget(m_rightTabs);
    splitter->setStretchFactor(0, 5);
    splitter->setStretchFactor(1, 6);

    rootLayout->addWidget(splitter, 1);
    setCentralWidget(central);
}

void MainWindow::setupMenusAndToolbar() {
    auto* fileMenu = menuBar()->addMenu("&File");
    auto* openAct = fileMenu->addAction("Open XML...", this, &MainWindow::onOpenFile, QKeySequence::Open);
    auto* sampleAct = fileMenu->addAction("Open Sample (input.xml)", this, &MainWindow::onOpenSample);
    fileMenu->addSeparator();
    auto* saveInAct = fileMenu->addAction("Save Input", this, &MainWindow::onSaveInput, QKeySequence::Save);
    auto* saveOutAct = fileMenu->addAction("Save Output As...", this, &MainWindow::onSaveOutput, QKeySequence::SaveAs);
    auto* exportImgAct = fileMenu->addAction("Export Graph Image...", this, &MainWindow::onExportGraphImage);
    fileMenu->addSeparator();
    fileMenu->addAction("Exit", this, &QWidget::close, QKeySequence::Quit);

    auto* editMenu = menuBar()->addMenu("&Edit");
    auto* undoAct = editMenu->addAction("Undo", m_inputEditor, &QPlainTextEdit::undo, QKeySequence::Undo);
    auto* redoAct = editMenu->addAction("Redo", m_inputEditor, &QPlainTextEdit::redo, QKeySequence::Redo);

    auto* xmlMenu = menuBar()->addMenu("&XML");
    xmlMenu->addAction("Verify", this, &MainWindow::onVerifyXml);
    xmlMenu->addAction("Verify && Auto-Fix", this, &MainWindow::onVerifyAndFixXml);
    xmlMenu->addSeparator();
    xmlMenu->addAction("Format (Prettify)", this, &MainWindow::onFormatXml);
    xmlMenu->addAction("Minify", this, &MainWindow::onMinifyXml);
    xmlMenu->addAction("Convert to JSON", this, &MainWindow::onXmlToJson);
    xmlMenu->addSeparator();
    xmlMenu->addAction("Compress", this, &MainWindow::onCompressXml);
    xmlMenu->addAction("Decompress", this, &MainWindow::onDecompressXml);

    auto* networkMenu = menuBar()->addMenu("&Network");
    networkMenu->addAction("Visualize Graph", this, &MainWindow::onRefreshGraph);
    networkMenu->addAction("Most Influencer", this, &MainWindow::onShowMostInfluencer);
    networkMenu->addAction("Most Active User", this, &MainWindow::onShowMostActive);

    auto* toolbar = addToolBar("Main Toolbar");
    toolbar->setMovable(false);
    toolbar->addAction(openAct);
    toolbar->addAction(sampleAct);
    toolbar->addAction(saveInAct);
    toolbar->addAction(saveOutAct);
    toolbar->addSeparator();
    toolbar->addAction(undoAct);
    toolbar->addAction(redoAct);
    toolbar->addSeparator();
    toolbar->addAction("Visualize Graph", this, &MainWindow::onRefreshGraph);
    toolbar->addAction(exportImgAct);
}

void MainWindow::applyStyleSheet() {
    setStyleSheet(R"(
        QMainWindow {
            background-color: #F1F5F9;
        }
        QWidget#tabPage {
            background-color: #F8FAFC;
        }
        QLabel {
            color: #0F172A;
            background: transparent;
        }
        QLabel#sectionTitle {
            font-size: 13px;
            font-weight: 600;
            color: #0F172A;
        }
        QLabel#mutedLabel {
            font-size: 11px;
            color: #64748B;
        }
        QLabel#bannerNeutral {
            background-color: #E2E8F0;
            color: #1E293B;
            border: 1px solid #CBD5E1;
            border-radius: 6px;
            padding: 8px 10px;
            font-weight: 500;
        }
        QLabel#bannerValid {
            background-color: #DCFCE7;
            color: #166534;
            border: 1px solid #86EFAC;
            border-radius: 6px;
            padding: 8px 10px;
            font-weight: 600;
        }
        QLabel#bannerInvalid {
            background-color: #FEE2E2;
            color: #991B1B;
            border: 1px solid #FCA5A5;
            border-radius: 6px;
            padding: 8px 10px;
            font-weight: 600;
        }
        QMenuBar {
            background-color: #FFFFFF;
            color: #0F172A;
            border-bottom: 1px solid #E2E8F0;
            padding: 2px 4px;
        }
        QMenuBar::item {
            background: transparent;
            color: #0F172A;
            padding: 4px 10px;
            border-radius: 4px;
        }
        QMenuBar::item:selected, QMenuBar::item:pressed {
            background-color: #DBEAFE;
            color: #1E40AF;
        }
        QMenu {
            background-color: #FFFFFF;
            color: #0F172A;
            border: 1px solid #CBD5E1;
            padding: 4px;
        }
        QMenu::item {
            padding: 6px 24px 6px 12px;
            border-radius: 4px;
            color: #0F172A;
        }
        QMenu::item:selected {
            background-color: #DBEAFE;
            color: #1E40AF;
        }
        QMenu::item:disabled {
            color: #94A3B8;
        }
        QMenu::separator {
            height: 1px;
            background-color: #E2E8F0;
            margin: 4px 8px;
        }
        QToolBar {
            background-color: #F8FAFC;
            border-bottom: 1px solid #CBD5E1;
            spacing: 4px;
            padding: 5px 8px;
        }
        QToolBar::separator {
            width: 1px;
            background-color: #CBD5E1;
            margin: 4px 6px;
        }
        QToolBar QToolButton {
            background-color: #FFFFFF;
            color: #0F172A;
            border: 1px solid #CBD5E1;
            border-radius: 5px;
            padding: 5px 10px;
            font-weight: 500;
        }
        QToolBar QToolButton:hover {
            background-color: #DBEAFE;
            border-color: #93C5FD;
            color: #1E40AF;
        }
        QToolBar QToolButton:pressed {
            background-color: #BFDBFE;
            border-color: #60A5FA;
            color: #1E3A8A;
        }
        QToolBar QToolButton:disabled {
            background-color: #F1F5F9;
            color: #94A3B8;
            border-color: #E2E8F0;
        }
        QTabWidget::pane {
            background-color: #F8FAFC;
            border: 1px solid #CBD5E1;
            border-radius: 0px 6px 6px 6px;
            top: -1px;
        }
        QTabBar::tab {
            background-color: #E2E8F0;
            color: #334155;
            border: 1px solid #CBD5E1;
            border-bottom: none;
            border-top-left-radius: 6px;
            border-top-right-radius: 6px;
            padding: 7px 14px;
            margin-right: 3px;
            font-weight: 500;
        }
        QTabBar::tab:selected {
            background-color: #F8FAFC;
            color: #0F172A;
            font-weight: 600;
            border-bottom: 1px solid #F8FAFC;
        }
        QTabBar::tab:hover:!selected {
            background-color: #DBEAFE;
            color: #1E40AF;
        }
        QGroupBox {
            font-weight: 600;
            color: #0F172A;
            border: 1px solid #CBD5E1;
            border-radius: 6px;
            margin-top: 22px;
            padding: 10px 12px;
            background-color: #FFFFFF;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            left: 2px;
            top: 2px;
            padding: 0 4px;
            color: #0F172A;
            background: transparent;
        }
        QLineEdit, QComboBox {
            background-color: #FFFFFF;
            color: #0F172A;
            border: 1px solid #CBD5E1;
            border-radius: 5px;
            padding: 5px 8px;
            selection-background-color: #2563EB;
            selection-color: #FFFFFF;
        }
        QLineEdit:focus, QComboBox:focus {
            border: 1px solid #2563EB;
        }
        QComboBox QAbstractItemView {
            background-color: #FFFFFF;
            color: #0F172A;
            border: 1px solid #CBD5E1;
            selection-background-color: #DBEAFE;
            selection-color: #1E40AF;
            outline: 0;
        }
        QPlainTextEdit, QListWidget, QTableWidget {
            background-color: #FFFFFF;
            color: #0F172A;
            border: 1px solid #CBD5E1;
            border-radius: 6px;
            selection-background-color: #2563EB;
            selection-color: #FFFFFF;
            alternate-background-color: #F8FAFC;
        }
        QGraphicsView {
            background-color: #F8FAFC;
            border: 1px solid #CBD5E1;
            border-radius: 6px;
        }
        QListWidget::item {
            padding: 7px 10px;
            border-bottom: 1px solid #E2E8F0;
            color: #0F172A;
        }
        QListWidget::item:selected {
            background-color: #DBEAFE;
            color: #1E40AF;
        }
        QHeaderView::section {
            background-color: #F1F5F9;
            color: #334155;
            font-weight: 600;
            border: none;
            border-bottom: 1px solid #CBD5E1;
            border-right: 1px solid #E2E8F0;
            padding: 6px 8px;
        }
        QTableWidget::item {
            padding: 4px 8px;
            color: #0F172A;
        }
        QTableWidget::item:selected {
            background-color: #DBEAFE;
            color: #1E40AF;
        }
        QPushButton {
            background-color: #2563EB;
            color: #FFFFFF;
            border: none;
            border-radius: 5px;
            padding: 6px 10px;
            font-weight: 500;
        }
        QPushButton:hover {
            background-color: #1D4ED8;
        }
        QPushButton:pressed {
            background-color: #1E40AF;
        }
        QPushButton:disabled {
            background-color: #CBD5E1;
            color: #64748B;
        }
        QSplitter::handle {
            background-color: #CBD5E1;
            width: 3px;
            margin: 0 2px;
        }
        QSplitter::handle:hover {
            background-color: #93C5FD;
        }
        QStatusBar {
            background-color: #F1F5F9;
            color: #334155;
            border-top: 1px solid #CBD5E1;
        }
        QToolTip {
            background-color: #1E293B;
            color: #F8FAFC;
            border: 1px solid #334155;
            padding: 4px 6px;
        }
    )");
}

void MainWindow::openFilePath(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "Open File", "Cannot open file:\n" + path);
        return;
    }

    QByteArray rawBytes = file.readAll();
    file.close();

    // If user opened a compressed XMLE1 file, offer direct decompression
    if (rawBytes.startsWith("XMLE1\n")) {
        m_lastCompressedData.assign(rawBytes.constData(), static_cast<size_t>(rawBytes.size()));
        m_outputIsCompressed = true;
        onDecompressXml();
        m_currentFilePath = path;
        statusBar()->showMessage("Loaded compressed file and decompressed: " + path);
        return;
    }

    m_lastCompressedData.clear();
    m_outputIsCompressed = false;
    m_inputEditor->setPlainText(QString::fromUtf8(rawBytes));
    m_currentFilePath = path;
    setWindowTitle("XML Editor — " + QFileInfo(path).fileName());
    statusBar()->showMessage("Opened: " + path);
}

void MainWindow::onOpenFile() {
    QString path = QFileDialog::getOpenFileName(
        this,
        "Open XML or Compressed File",
        QString(),
        "XML & Compressed Files (*.xml *.comp *.txt);;All Files (*)"
    );
    if (!path.isEmpty()) {
        openFilePath(path);
    }
}

void MainWindow::onOpenSample() {
    const QStringList candidates = {
        QDir::currentPath() + "/src/input.xml",
        QCoreApplication::applicationDirPath() + "/src/input.xml",
        QCoreApplication::applicationDirPath() + "/../src/input.xml",
        QCoreApplication::applicationDirPath() + "/../../src/input.xml"
    };

    for (const QString& candidate : candidates) {
        if (QFileInfo::exists(candidate)) {
            openFilePath(QFileInfo(candidate).canonicalFilePath());
            return;
        }
    }

    QMessageBox::information(
        this,
        "Sample File Not Found",
        "Could not locate src/input.xml automatically. Use File -> Open XML... to browse for it."
    );
}

void MainWindow::onSaveInput() {
    QString path = m_currentFilePath;
    if (path.isEmpty()) {
        path = QFileDialog::getSaveFileName(
            this, "Save XML Input", "input.xml", "XML Files (*.xml);;All Files (*)"
        );
        if (path.isEmpty()) return;
    }

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(this, "Save Input", "Cannot write file:\n" + path);
        return;
    }
    file.write(m_inputEditor->toPlainText().toUtf8());
    file.close();

    m_currentFilePath = path;
    setWindowTitle("XML Editor — " + QFileInfo(path).fileName());
    statusBar()->showMessage("Saved input to: " + path);
}

void MainWindow::onSaveOutput() {
    QString defaultName = "output" + m_suggestedOutputExt;
    QString filter = "All Files (*)";
    if (m_suggestedOutputExt == ".json") {
        filter = "JSON Files (*.json);;All Files (*)";
    } else if (m_suggestedOutputExt == ".comp") {
        filter = "Compressed XML (*.comp);;All Files (*)";
    } else {
        filter = "XML Files (*.xml);;All Files (*)";
    }

    QString path = QFileDialog::getSaveFileName(this, "Save Output As", defaultName, filter);
    if (path.isEmpty()) return;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(this, "Save Output", "Cannot write file:\n" + path);
        return;
    }

    if (m_outputIsCompressed && !m_lastCompressedData.empty()) {
        file.write(m_lastCompressedData.data(), static_cast<qint64>(m_lastCompressedData.size()));
    } else {
        file.write(m_outputViewer->toPlainText().toUtf8());
    }
    file.close();
    statusBar()->showMessage("Saved output to: " + path);
}

void MainWindow::onExportGraphImage() {
    Graph graph;
    if (!buildValidatedGraph(graph, true)) return;

    m_graphWidget->setGraph(graph, graph.mostInfluencer(), graph.mostActive());
    QString path = QFileDialog::getSaveFileName(
        this,
        "Export Social Network Graph",
        "social_network.png",
        "PNG Image (*.png);;JPEG Image (*.jpg *.jpeg)"
    );
    if (path.isEmpty()) return;

    if (m_graphWidget->exportImage(path)) {
        statusBar()->showMessage("Exported graph image to: " + path);
    } else {
        QMessageBox::warning(this, "Export Image", "Failed to save image to:\n" + path);
    }
}

void MainWindow::setValidationBanner(bool valid, const QString& text) {
    m_validationBanner->setObjectName(valid ? "bannerValid" : "bannerInvalid");
    m_validationBanner->setText(text);
    m_validationBanner->style()->unpolish(m_validationBanner);
    m_validationBanner->style()->polish(m_validationBanner);
}

void MainWindow::showOutputText(const QString& text, const QString& suggestedExtension, bool isCompressed) {
    m_suggestedOutputExt = suggestedExtension;
    m_outputIsCompressed = isCompressed;
    m_outputViewer->setPlainText(text);
    m_rightTabs->setCurrentIndex(0);
}

void MainWindow::onVerifyXml() {
    const std::string xml = m_inputEditor->toPlainText().toStdString();
    if (xml.empty()) {
        QMessageBox::information(this, "Verify XML", "Input XML is empty.");
        return;
    }

    CheckResult result = checkXml(xml);
    m_errorList->clear();

    if (result.valid()) {
        m_errorList->setVisible(false);
        setValidationBanner(true, "Valid XML — 0 errors found.");
        statusBar()->showMessage("XML is valid.");
    } else {
        setValidationBanner(false, QString("Invalid XML — %1 error(s) found. Click an error to jump to its line.")
                                       .arg(result.errors.size()));
        for (const XmlError& err : result.errors) {
            auto* item = new QListWidgetItem(
                QString("Line %1: %2").arg(err.line).arg(QString::fromStdString(err.message)),
                m_errorList
            );
            item->setData(Qt::UserRole, err.line);
        }
        m_errorList->setVisible(true);
        statusBar()->showMessage(QString("Found %1 XML error(s).").arg(result.errors.size()));
    }

    m_rightTabs->setCurrentIndex(0);
}

void MainWindow::onVerifyAndFixXml() {
    const std::string xml = m_inputEditor->toPlainText().toStdString();
    if (xml.empty()) {
        QMessageBox::information(this, "Verify & Fix", "Input XML is empty.");
        return;
    }

    CheckResult result = checkXml(xml);
    m_errorList->clear();

    if (result.valid()) {
        m_errorList->setVisible(false);
        setValidationBanner(true, "XML is already valid — no fixes needed.");
        showOutputText(QString::fromStdString(xml), ".xml");
        return;
    }

    for (const XmlError& err : result.errors) {
        auto* item = new QListWidgetItem(
            QString("Line %1: %2").arg(err.line).arg(QString::fromStdString(err.message)),
            m_errorList
        );
        item->setData(Qt::UserRole, err.line);
    }
    m_errorList->setVisible(true);

    if (!checkXml(result.fixed).valid()) {
        setValidationBanner(false, "Auto-repair could not fix all XML errors.");
        showOutputText(QString::fromStdString(result.fixed), ".xml");
        return;
    }

    setValidationBanner(true, QString("Fixed %1 error(s). Preview shown below — click 'Apply Output to Input' to replace editor text.")
                                  .arg(result.errors.size()));
    showOutputText(QString::fromStdString(result.fixed), ".xml");
    statusBar()->showMessage("XML repaired successfully.");
}

void MainWindow::onFormatXml() {
    const std::string xml = m_inputEditor->toPlainText().toStdString();
    if (xml.empty()) return;

    CheckResult check = checkXml(xml);
    if (!check.valid()) {
        onVerifyXml();
        QMessageBox::warning(this, "Format XML", "Input XML has errors. Run 'Verify & Fix' first.");
        return;
    }

    std::string formatted = formatXml(xml, 4);
    setValidationBanner(true, "Formatted XML (4-space indentation).");
    m_errorList->setVisible(false);
    showOutputText(QString::fromStdString(formatted), ".xml");
    statusBar()->showMessage("Formatted XML.");
}

void MainWindow::onMinifyXml() {
    const std::string xml = m_inputEditor->toPlainText().toStdString();
    if (xml.empty()) return;

    CheckResult check = checkXml(xml);
    if (!check.valid()) {
        onVerifyXml();
        QMessageBox::warning(this, "Minify XML", "Input XML has errors. Run 'Verify & Fix' first.");
        return;
    }

    std::string minified = minifyXml(xml);
    setValidationBanner(true, QString("Minified XML: %1 bytes -> %2 bytes.")
                                  .arg(xml.size())
                                  .arg(minified.size()));
    m_errorList->setVisible(false);
    showOutputText(QString::fromStdString(minified), ".xml");
    statusBar()->showMessage("Minified XML.");
}

void MainWindow::onXmlToJson() {
    const std::string xml = m_inputEditor->toPlainText().toStdString();
    if (xml.empty()) return;

    CheckResult check = checkXml(xml);
    if (!check.valid()) {
        onVerifyXml();
        QMessageBox::warning(this, "XML to JSON", "Input XML has errors. Run 'Verify & Fix' first.");
        return;
    }

    std::string json = xmlToJson(xml);
    setValidationBanner(true, "Converted XML to pretty-printed JSON.");
    m_errorList->setVisible(false);
    showOutputText(QString::fromStdString(json), ".json");
    statusBar()->showMessage("Converted XML to JSON.");
}

void MainWindow::onCompressXml() {
    const std::string xml = m_inputEditor->toPlainText().toStdString();
    if (xml.empty()) return;

    m_lastCompressedData = compressXml(xml);
    double ratio = xml.empty() ? 0.0 : (100.0 * (1.0 - static_cast<double>(m_lastCompressedData.size()) / xml.size()));

    QString summary = QString(
        "Compression complete (lossless XMLE1 format)\n"
        "Original size:   %1 bytes\n"
        "Compressed size: %2 bytes\n"
        "Space saved:     %3%\n\n"
        "Use 'Save Output As...' to save the .comp file, or click 'Decompress' to verify lossless round-trip."
    ).arg(xml.size()).arg(m_lastCompressedData.size()).arg(ratio, 0, 'f', 1);

    setValidationBanner(true, QString("Compressed: %1 -> %2 bytes (%3% smaller).")
                                  .arg(xml.size())
                                  .arg(m_lastCompressedData.size())
                                  .arg(ratio, 0, 'f', 1));
    m_errorList->setVisible(false);
    showOutputText(summary, ".comp", true);
    statusBar()->showMessage("Compressed XML.");
}

void MainWindow::onDecompressXml() {
    std::string source = m_lastCompressedData;
    if (source.empty()) {
        QString path = QFileDialog::getOpenFileName(
            this, "Select Compressed (.comp) File", QString(), "Compressed XML (*.comp);;All Files (*)"
        );
        if (path.isEmpty()) return;
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) {
            QMessageBox::warning(this, "Decompress", "Cannot open file:\n" + path);
            return;
        }
        QByteArray bytes = file.readAll();
        source.assign(bytes.constData(), static_cast<size_t>(bytes.size()));
    }

    try {
        std::string restored = decompressXml(source);
        setValidationBanner(true, QString("Decompressed successfully (%1 bytes restored).").arg(restored.size()));
        m_errorList->setVisible(false);
        showOutputText(QString::fromStdString(restored), ".xml", false);
        statusBar()->showMessage("Decompressed XML successfully.");
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Decompress Error", QString::fromUtf8(e.what()));
    }
}

void MainWindow::onApplyOutputToInput() {
    if (m_outputIsCompressed) {
        QMessageBox::information(this, "Apply Output", "Cannot copy compressed binary summary into XML input. Decompress first.");
        return;
    }
    const QString text = m_outputViewer->toPlainText();
    if (text.isEmpty()) return;
    m_inputEditor->setPlainText(text);
    statusBar()->showMessage("Applied output text to XML input editor.");
}

bool MainWindow::buildValidatedGraph(Graph& outGraph, bool showErrors) {
    const std::string xml = m_inputEditor->toPlainText().toStdString();
    if (xml.empty()) {
        if (showErrors) {
            QMessageBox::information(this, "Social Network", "Load or enter an XML file first.");
        }
        return false;
    }

    CheckResult check = checkXml(xml);
    if (!check.valid()) {
        if (showErrors) {
            onVerifyXml();
            QMessageBox::warning(this, "Invalid XML", "XML must be valid before building the social graph. Run 'Verify & Fix' first.");
        }
        return false;
    }

    outGraph.build(xml);
    return true;
}

void MainWindow::onRefreshGraph() {
    Graph graph;
    if (!buildValidatedGraph(graph, true)) return;

    const int influencer = graph.mostInfluencer();
    const int active = graph.mostActive();
    m_rightTabs->setCurrentIndex(1);
    m_graphWidget->setGraph(graph, influencer, active);

    int edgeCount = 0;
    for (int i = 0; i < graph.size(); ++i) {
        edgeCount += static_cast<int>(graph.user(i).following.size());
    }
    m_graphSummaryLabel->setText(QString("Users: %1 | Edges: %2").arg(graph.size()).arg(edgeCount));
    QTimer::singleShot(0, m_graphWidget, &GraphWidget::resetView);
    statusBar()->showMessage("Social network graph updated.");
}

void MainWindow::onShowMostInfluencer() {
    Graph graph;
    if (!buildValidatedGraph(graph, true)) return;

    int idx = graph.mostInfluencer();
    if (idx == -1) {
        m_influencerLabel->setText("No users found");
    } else {
        const User& u = graph.user(idx);
        m_influencerLabel->setText(
            QString("ID: %1 — %2 (%3 followers)")
                .arg(QString::fromStdString(u.id))
                .arg(QString::fromStdString(u.name))
                .arg(u.followers.size())
        );
    }
    m_rightTabs->setCurrentIndex(2);
}

void MainWindow::onShowMostActive() {
    Graph graph;
    if (!buildValidatedGraph(graph, true)) return;

    int idx = graph.mostActive();
    if (idx == -1) {
        m_activeLabel->setText("No users found");
    } else {
        const User& u = graph.user(idx);
        m_activeLabel->setText(
            QString("ID: %1 — %2 (Followers: %3, Following: %4)")
                .arg(QString::fromStdString(u.id))
                .arg(QString::fromStdString(u.name))
                .arg(u.followers.size())
                .arg(u.following.size())
        );
    }
    m_rightTabs->setCurrentIndex(2);
}

void MainWindow::populateUsersTable(const Graph& graph, const std::vector<int>& indices) {
    m_analysisResultsTable->setRowCount(0);
    for (int idx : indices) {
        if (idx < 0 || idx >= graph.size()) continue;
        const User& u = graph.user(idx);
        int row = m_analysisResultsTable->rowCount();
        m_analysisResultsTable->insertRow(row);
        m_analysisResultsTable->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(u.id)));
        m_analysisResultsTable->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(u.name)));
        m_analysisResultsTable->setItem(row, 2, new QTableWidgetItem(QString::number(u.followers.size())));
        m_analysisResultsTable->setItem(row, 3, new QTableWidgetItem(QString::number(u.following.size())));
    }
}

void MainWindow::onFindMutualFollowers() {
    Graph graph;
    if (!buildValidatedGraph(graph, true)) return;

    try {
        for (int i = 0; i < graph.size(); ++i) {
            parseNumericId(graph.user(i).id);
        }

        const QStringList parts = m_mutualIdsInput->text().split(',');
        std::vector<int> targetIds;
        for (const QString& raw : parts) {
            QString trimmed = raw.trimmed();
            if (!trimmed.isEmpty()) {
                targetIds.push_back(parseNumericId(trimmed.toStdString()));
            }
        }

        if (targetIds.size() < 2) {
            QMessageBox::information(this, "Mutual Followers", "Enter at least two comma-separated user IDs (e.g., 2,3).");
            return;
        }

        std::vector<int> commonIds = getMutualFollowers(graph.followersMap(), targetIds);
        std::vector<int> indices;
        for (int id : commonIds) {
            int idx = graph.indexOf(std::to_string(id));
            if (idx != -1) indices.push_back(idx);
        }

        populateUsersTable(graph, indices);
        statusBar()->showMessage(QString("Found %1 mutual follower(s).").arg(indices.size()));
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Mutual Followers", QString::fromUtf8(e.what()));
    }
}

void MainWindow::onSuggestUsers() {
    Graph graph;
    if (!buildValidatedGraph(graph, true)) return;

    const std::string targetId = m_suggestIdInput->text().trimmed().toStdString();
    if (targetId.empty()) {
        QMessageBox::information(this, "Suggest Connections", "Enter a user ID first.");
        return;
    }

    if (graph.indexOf(targetId) == -1) {
        QMessageBox::information(this, "Suggest Connections", "User ID not found in the XML.");
        m_analysisResultsTable->setRowCount(0);
        return;
    }

    std::vector<int> suggested = suggestUsers(graph, targetId);
    populateUsersTable(graph, suggested);
    statusBar()->showMessage(QString("Found %1 suggested connection(s) for user %2.")
                                 .arg(suggested.size())
                                 .arg(QString::fromStdString(targetId)));
}

void MainWindow::onSearchPosts() {
    const std::string xml = m_inputEditor->toPlainText().toStdString();
    const std::string query = m_searchQueryInput->text().trimmed().toStdString();
    if (xml.empty() || query.empty()) {
        QMessageBox::information(this, "Post Search", "Enter XML input and a search term first.");
        return;
    }

    const QString mode = m_searchModeCombo->currentData().toString();
    std::vector<PostMatch> matches = (mode == "topic")
        ? searchPostsByTopic(xml, query)
        : searchPostsByWord(xml, query);

    m_searchResultsList->clear();
    if (matches.empty()) {
        m_searchResultsList->addItem("No matching posts found.");
    } else {
        for (const PostMatch& m : matches) {
            QStringList topics;
            for (const std::string& t : m.topics) {
                topics << QString::fromStdString(t);
            }
            QString entry = QString("[%1 | ID: %2]  Topics: %3\n%4")
                                .arg(QString::fromStdString(m.userName))
                                .arg(QString::fromStdString(m.userId))
                                .arg(topics.isEmpty() ? "(none)" : topics.join(", "))
                                .arg(QString::fromStdString(m.body));
            m_searchResultsList->addItem(entry);
        }
    }

    statusBar()->showMessage(QString("Post search returned %1 match(es).").arg(matches.size()));
}

void MainWindow::onErrorItemClicked(QListWidgetItem* item) {
    if (!item) return;
    int line = item->data(Qt::UserRole).toInt();
    if (line <= 0) return;

    QTextBlock block = m_inputEditor->document()->findBlockByLineNumber(line - 1);
    if (!block.isValid()) return;

    QTextCursor cursor(block);
    m_inputEditor->setTextCursor(cursor);
    m_inputEditor->centerCursor();
    m_inputEditor->setFocus();
}

void MainWindow::onInputCursorChanged() {
    QTextCursor cursor = m_inputEditor->textCursor();
    int line = cursor.blockNumber() + 1;
    int col = cursor.columnNumber() + 1;
    int totalLines = m_inputEditor->document()->blockCount();
    int totalChars = m_inputEditor->toPlainText().size();
    m_inputStatsLabel->setText(
        QString("Ln %1, Col %2 | Lines: %3 | Chars: %4")
            .arg(line).arg(col).arg(totalLines).arg(totalChars)
    );
}

} // namespace gui

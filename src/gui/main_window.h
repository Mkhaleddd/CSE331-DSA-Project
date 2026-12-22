#pragma once

#include "../network/graph.h"

#include <QMainWindow>
#include <QString>
#include <string>

class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QPlainTextEdit;
class QTabWidget;
class QTableWidget;

namespace gui {

class GraphWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

    void openFilePath(const QString& path);

private slots:
    // File operations
    void onOpenFile();
    void onOpenSample();
    void onSaveInput();
    void onSaveOutput();
    void onExportGraphImage();

    // XML operations
    void onVerifyXml();
    void onVerifyAndFixXml();
    void onFormatXml();
    void onMinifyXml();
    void onXmlToJson();
    void onCompressXml();
    void onDecompressXml();
    void onApplyOutputToInput();

    // Graph & Network Analysis operations
    void onRefreshGraph();
    void onShowMostInfluencer();
    void onShowMostActive();
    void onFindMutualFollowers();
    void onSuggestUsers();
    void onSearchPosts();

    // Editor & diagnostics helpers
    void onErrorItemClicked(QListWidgetItem* item);
    void onInputCursorChanged();

private:
    void setupUi();
    void setupMenusAndToolbar();
    void applyStyleSheet();

    bool buildValidatedGraph(Graph& outGraph, bool showErrors = true);
    void setValidationBanner(bool valid, const QString& text);
    void showOutputText(const QString& text, const QString& suggestedExtension, bool isCompressed = false);
    void populateUsersTable(const Graph& graph, const std::vector<int>& indices);

    // State
    QString m_currentFilePath;
    QString m_suggestedOutputExt = ".xml";
    bool m_outputIsCompressed = false;
    std::string m_lastCompressedData;

    // Input pane
    QPlainTextEdit* m_inputEditor = nullptr;
    QLabel* m_inputStatsLabel = nullptr;

    // Right tabbed pane
    QTabWidget* m_rightTabs = nullptr;

    // Tab 1: Output & Validation
    QLabel* m_validationBanner = nullptr;
    QListWidget* m_errorList = nullptr;
    QPlainTextEdit* m_outputViewer = nullptr;

    // Tab 2: Graph Visualizer
    GraphWidget* m_graphWidget = nullptr;
    QLabel* m_graphSummaryLabel = nullptr;

    // Tab 3: Network Analysis & Post Search
    QLabel* m_influencerLabel = nullptr;
    QLabel* m_activeLabel = nullptr;
    QLineEdit* m_mutualIdsInput = nullptr;
    QLineEdit* m_suggestIdInput = nullptr;
    QTableWidget* m_analysisResultsTable = nullptr;
    QLineEdit* m_searchQueryInput = nullptr;
    QComboBox* m_searchModeCombo = nullptr;
    QListWidget* m_searchResultsList = nullptr;
};

} // namespace gui

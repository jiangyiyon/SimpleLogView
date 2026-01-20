#include "StatusView.h"
#include <QTimer>

StatusView::StatusView(QWidget* parent)
    : QWidget(parent)
    , status_label_(nullptr)
    , progress_bar_(nullptr)
{
    setupUI();
}

StatusView::~StatusView() {
    // Child widgets will be automatically deleted by parent
}

void StatusView::setMessage(const QString& message) {
    if (!status_label_) {
        return;
    }

    status_label_->setText(message);

    // Emit signal for testing/monitoring
    emit statusChanged(message);
}

void StatusView::showProgress() {
    if (!progress_bar_) {
        return;
    }

    progress_bar_->show();
    progress_bar_->setRange(0, 100);
    progress_bar_->setValue(0);
}

void StatusView::hideProgress() {
    if (!progress_bar_) {
        return;
    }

    progress_bar_->hide();
}

void StatusView::setProgress(int current, int total) {
    if (!progress_bar_ || total <= 0) {
        return;
    }

    int percentage = static_cast<int>((static_cast<double>(current) / total) * 100.0);
    progress_bar_->setValue(percentage);

    QString status = QString("Loading: %1% (%2/%3)")
                     .arg(percentage)
                     .arg(current)
                     .arg(total);

    status_label_->setText(status);
}

// Method to show progress with current and total values
void StatusView::showProgress(int current, int total) {
    setProgress(current, total);
    progress_bar_->show();
}

void StatusView::clear() {
    if (status_label_) {
        status_label_->clear();
    }

    if (progress_bar_) {
        hideProgress();
    }
}

void StatusView::setupUI() {
    QHBoxLayout* layout = new QHBoxLayout(this);
    layout->setContentsMargins(5, 5, 5, 5);
    layout->setSpacing(10);

    // Status label
    status_label_ = new QLabel("Ready", this);
    status_label_->setObjectName("statusLabel");
    status_label_->setStyleSheet("QLabel { padding: 2px; }");

    // Progress bar
    progress_bar_ = new QProgressBar(this);
    progress_bar_->setObjectName("progressBar");
    progress_bar_->setRange(0, 100);
    progress_bar_->setValue(0);
    progress_bar_->setTextVisible(false); // Hide percentage text, use custom format
    progress_bar_->hide(); // Initially hidden
    progress_bar_->setMinimumWidth(200);
    progress_bar_->setMaximumWidth(400);

    // Add widgets to layout
    layout->addWidget(status_label_);
    layout->addStretch();
    layout->addWidget(progress_bar_);

    setLayout(layout);
}

// Tests all classes and dialogs, used to measure the code coverage
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QImage>
#include <QLineEdit>
#include <QPixmap>
#include <QPushButton>
#include <QTimer>

#include "qthistogramequalizationermaindialog.h"
#include "qthistogramequalizationermenudialog.h"
#include "histogramequalizationermaindialog.h"
#include "histogramequalizationermenudialog.h"

namespace {

int n_errors = 0;

void check(const bool condition, const std::string& description)
{
  if (!condition)
  {
    std::cerr << "Test failed: " << description << '\n';
    ++n_errors;
  }
}

const std::string source_filename = "histogramequalizationer_test_source.png";
const std::string not_an_image_filename = "histogramequalizationer_test_not_an_image.txt";
const std::string result_filename = "histogramequalizationer_test_result.png";

/// An image with a dark and a light pixel
QImage create_source()
{
  QImage image(2, 1, QImage::Format_RGB32);
  image.setPixel(0, 0, qRgb(10, 10, 10));
  image.setPixel(1, 0, qRgb(20, 20, 20));
  return image;
}

void test_main_dialog()
{
  const QImage result = ribi::HistogramEqualizationerMainDialog::DoHistogramEqualization(create_source());
  check(qRed(result.pixel(0, 0)) < qRed(result.pixel(1, 0)), "The darker pixel stays darker");
  check(qRed(result.pixel(1, 0)) > 100, "The contrast is increased");
  check(ribi::GetCumulativeHistogram(std::vector<int>( {1, 2, 3} )) == std::vector<int>( {1, 3, 6} ), "GetCumulativeHistogram");
}

void test_menu_dialog()
{
  ribi::HistogramEqualizationerMenuDialog d;
  for (const std::string arg: {"--about", "--help", "--history", "--licence", "--version"})
  {
    check(d.Execute( {"HistogramEqualizationer", arg} ) == 0, "Command-line argument " + arg);
  }
  check(d.Execute( {"HistogramEqualizationer"} ) == 1, "Without arguments, show the help");
  check(d.Execute( {"HistogramEqualizationer", "-x", "y"} ) == 1, "Unknown argument");
  check(d.Execute( {"HistogramEqualizationer", "-f", "absent.png"} ) == 1, "Absent file");
  create_source().save(source_filename.c_str());
  check(d.Execute( {"HistogramEqualizationer", "--filename", source_filename} ) == 0, "Equalize an image");
}

/// The filenames to select in the next file dialogs.
/// An empty filename cancels the file dialog
std::deque<std::string> filenames_to_select;

/// Handle every modal dialog regularly, so that a modal dialog does not block the test:
/// a file dialog selects the next filename, any other dialog is closed
void handle_modal_dialogs_regularly()
{
  QTimer * const timer = new QTimer(qApp);
  QObject::connect(timer, &QTimer::timeout, []()
    {
      QWidget * const w = QApplication::activeModalWidget();
      if (!w) return;
      QFileDialog * const file_dialog = qobject_cast<QFileDialog*>(w);
      if (file_dialog && !filenames_to_select.empty() && !filenames_to_select.front().empty())
      {
        // Type the filename, as a file dialog may not have read its folder yet
        file_dialog->findChild<QLineEdit*>("fileNameEdit")->setText(
          QDir::current().absoluteFilePath(filenames_to_select.front().c_str())
        );
        filenames_to_select.pop_front();
        static_cast<QDialog*>(file_dialog)->accept();
        return;
      }
      if (file_dialog && !filenames_to_select.empty()) filenames_to_select.pop_front();
      w->close();
    }
  );
  timer->start(100);
}

void test_qt_main_dialog()
{
  create_source().save(source_filename.c_str());
  {
    std::ofstream f(not_an_image_filename);
    f << "Not an image\n";
  }
  ribi::QtHistogramEqualizationerMainDialog d;
  d.show();
  // Saving before loading an image does nothing
  filenames_to_select = { result_filename };
  d.findChild<QPushButton*>("button_save")->click();
  check(!QFile::exists(result_filename.c_str()), "Nothing is saved before loading an image");
  // Cancel loading, load something that is not an image, then load an image twice
  filenames_to_select = { "", not_an_image_filename, source_filename, source_filename };
  for (int i = 0; i != 4; ++i) d.findChild<QPushButton*>("button_load")->click();
  // Cancel saving, then save
  filenames_to_select = { "", result_filename };
  d.findChild<QPushButton*>("button_save")->click();
  d.findChild<QPushButton*>("button_save")->click();
  check(QFile::exists(result_filename.c_str()), "The result is saved");
  check(filenames_to_select.empty(), "All file dialogs are shown");
}

void test_qt_menu_dialog()
{
  ribi::QtHistogramEqualizationerMenuDialog d;
  d.show();
  d.findChild<QPushButton*>("button_about")->click();
  d.findChild<QPushButton*>("button_start")->click();
  check(d.isVisible(), "The menu is visible");
  d.findChild<QPushButton*>("button_quit")->click();
  check(!d.isVisible(), "Quit closes the menu");
}

} //~namespace

int main(int argc, char * argv[])
{
  QApplication app(argc, argv);
  test_menu_dialog();
  handle_modal_dialogs_regularly();
  test_main_dialog();
  test_qt_main_dialog();
  test_qt_menu_dialog();

  for (const std::string& filename: {source_filename, not_an_image_filename, result_filename})
  {
    std::remove(filename.c_str());
  }

  if (n_errors != 0)
  {
    std::cerr << n_errors << " test(s) failed\n";
    return EXIT_FAILURE;
  }
  std::cout << "All tests passed\n";
  return EXIT_SUCCESS;
}

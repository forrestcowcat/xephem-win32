// CowKit (c) 2026 Forrest Cowcat. MIT, see LICENSE.
#include "rhi_qt.h"
#include <QApplication>
#include <QComboBox>
#include <QLabel>
#include <QPainter>
#include <QTimer>
#include <QVBoxLayout>
#include <cmath>
using namespace win32rhi;
int main(int argc,char** argv) {
    QApplication app(argc,argv);
    QWidget host;
    host.setWindowTitle(QStringLiteral("CowKit  /  Win32RHI"));
    auto* layout=new QVBoxLayout(&host);
    auto* picker=new QComboBox;
    auto* status=new QLabel;
    layout->addWidget(picker);
    layout->addWidget(status);
    for (auto k:{"d3d11","d3d12","d3d9","opengl","gles","vulkan","cpu"})
        picker->addItem(QString::fromLatin1(k));
    qt::Widget* canvas=nullptr;
    QString device;
    auto select=[&] {
        delete canvas;
        canvas=nullptr;
        if (started()!=Api::None) stop();
        const auto k=picker->currentText().toStdString();
        std::string why;
        device=QStringLiteral("QPainter / CPU");
        if (k!="cpu") {
            if (start(apiOfKey(k),false,why)) device=QString::fromUtf8(info());
            else device+=QStringLiteral("   |   ")+QString::fromStdString(why);
        }
        canvas=new qt::Widget;
        canvas->setMinimumSize(480,270);
        layout->addWidget(canvas,1);
    };
    select();
    QObject::connect(picker,&QComboBox::currentTextChanged,&host,select);
    QTimer clock;
    int phase=0;
    QObject::connect(&clock,&QTimer::timeout,&host,[&]{
        QImage image(960,540,QImage::Format_RGB32);
        image.fill(0xff0b1422u);
        QPainter p(&image);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QColor(30,50,68));
        for (int i=0;i<=24;++i) p.drawLine(i*40,100,i*40,460);
        for (int j=100;j<=460;j+=40) p.drawLine(0,j,960,j);
        QFont font=p.font();font.setPixelSize(22);font.setBold(true);p.setFont(font);
        p.setPen(QColor(219,239,248));
        p.drawText(36,58,QStringLiteral("WIN32RHI     /     Qt %1     /     %2").arg(
            QString::fromLatin1(qVersion()),picker->currentText().toUpper()));
        for (int i=0;i<72;++i) {
            const double a=0.5+0.32*std::sin(i*.22+phase*.07)+0.16*std::sin(i*.55-phase*.1);
            const int h=10+int(300*a);
            p.fillRect(49+i*12,435-h,8,h,QColor::fromHsv(165+i,180,234));
        }
        p.setPen(QColor(125,168,190));font.setPixelSize(15);p.setFont(font);
        p.drawText(36,507,QStringLiteral("QPainter    /    RGB32    /    960 × 540    /    frame %1").arg(phase));
        p.end();
        canvas->setFrame(image);
        const auto error=canvas->view()->lastError();
        status->setText(error.isEmpty()?device:QStringLiteral("CPU fallback: ")+error);
        phase=(phase+1)%100000;
    });
    clock.start(33);
    host.resize(840,550);
    host.show();
    const int code=app.exec();
    clock.stop();
    delete canvas;
    if (started()!=Api::None) stop();
    return code;
}

#pragma once
#include <QtCore>

namespace selector {
// Firmware load options for the standard Windows BCD {bootmgr} object.
// A path-only registration causes Windows to create a second, preferred entry.
inline QByteArray windowsOptions(){
    QByteArray data=QByteArray::fromHex("57494e444f575300010000008800000078000000");
    for(char c:QByteArray("BCDOBJECT={9dea862c-5cdd-4e70-acc1-f32b344d4795}")){
        data.append(c);
        data.append(char(0));
    }
    data+=QByteArray::fromHex("000000120100000010000000040000007fff0400");
    return data;
}
// Match an active HD() entry by its GPT identity and full EFI path. Labels
// are user-editable, and a stale Boot#### can refer to a removed drive.
inline QString windowsEntry(QString firmware,QStringList esps) {
    firmware=firmware.toLower();
    QRegularExpression orderRe("(?m)^bootorder: +([a-f0-9,]+) *$");
    auto order=orderRe.match(firmware).captured(1).split(',');
    QRegularExpression entry(R"(^boot([0-9a-f]{4})\*.*?hd\(\d+,gpt,([a-f0-9-]{36}),0x[a-f0-9]+,0x[a-f0-9]+\)/(?:file\()?\\efi\\microsoft\\boot\\bootmgfw\.efi(?:\)|$|\s|57494e444f575300))");
    QMap<QString,QString> candidates;
    for(auto &line:firmware.split('\n')){
        auto m=entry.match(line);
        if(m.hasMatch() && order.contains(m.captured(1)) && esps.contains(m.captured(2)))
            candidates.insert(m.captured(1),m.captured(2));
    }
    if(QSet<QString>(candidates.cbegin(),candidates.cend()).size()!=1)return {};
    for(auto &id:order)if(candidates.contains(id))return id.toUpper();
    return {};
}
}

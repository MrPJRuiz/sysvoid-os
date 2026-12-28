#include "boot_order.h"
int main(){
    using selector::windowsEntry;
    auto opts=selector::windowsOptions();
    if(opts.size()!=136 || QCryptographicHash::hash(opts,QCryptographicHash::Sha256).toHex()!="b592e43628ac3466995d1a757e27abe09f6cb2ec7aa861b3afaaea0747ec7242")return 7;
    QString disk="6d5b116b-b30a-47d3-8379-8a527dbddab3";
    QString other="11111111-b30a-47d3-8379-8a527dbddab3";
    QString hdr="BootCurrent: 0003\nBootOrder: 0003,000A,0002\n";
    QString win="Boot000A* Windows Boot Manager\tHD(1,GPT,"+disk+",0x800,0x80000)/";
    QString path="\\EFI\\Microsoft\\Boot\\bootmgfw.efi";
    QString fw=hdr+win+path;
    if(windowsEntry(fw,{disk})!="000A" || windowsEntry(hdr+win+"File("+path+")",{disk})!="000A")return 1;
    if(windowsEntry(fw+"57494e444f5753000100",{disk})!="000A")return 2;
    if(!windowsEntry(fw,{other}).isEmpty())return 3;
    if(!windowsEntry(hdr+win+"\\EFI\\BOOT\\BOOTX64.EFI",{disk}).isEmpty())return 4;
    if(!windowsEntry(fw+"\n"+QString(win).replace("000A","0002").replace(disk,other)+path,{disk,other}).isEmpty())return 5;
    if(!windowsEntry(QString(fw).replace("A*","A "),{disk}).isEmpty())return 6;
}

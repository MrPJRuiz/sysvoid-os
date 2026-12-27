"""Apply narrowly scoped QML fixes to freshly unpacked KDE Plasma 6.8.4 sources."""
from pathlib import Path

def edit(path, changes):
    f = Path(path)
    text = f.read_text()
    for before, after in changes:
        if before not in text:
            raise RuntimeError(f"Unexpected KDE source in {path}: {before}")
        text = text.replace(before,after,1) if before.startswith("Component.onCompleted:") else text.replace(before,after)
    f.write_text(text)

edit('plasma-desktop-6.8.4/kcms/mouse/ui/main.qml',[
    ('device: backend.inputDevices[','device: backend?.inputDevices?.['),
    ('return root.backend.buttonMappingCount','if (!root.backend) return false\n            return root.backend.buttonMappingCount'),
    ('model: root.backend.inputDevices','model: root.backend?.inputDevices ?? []'),
    ('root.device !== null && root.backend.inputDevices.length','root.device !== null && root.backend !== null && root.backend.inputDevices.length')
])
# The display component has a separate id scope from its parent action.
edit('plasma-firewall-6.8.4/kcm/ui/main.qml',[
    ('text: enabledCheckBox.text','id: firewallAction\n            property var control: null\n            text: control?.text ?? ""'),
    ('enabled: enabledCheckBox.enabled','enabled: control?.enabled ?? false'),
    ('checked: enabledCheckBox.checked','checked: kcm.client.enabled'),
    ('enabledCheckBox.toggle()', 'if (control) control.click()'),
    ('Component.onCompleted: bindCurrent()', 'Component.onCompleted: { firewallAction.control = enabledCheckBox; bindCurrent() }')
])
edit('plasma-workspace-6.8.4/kcms/users/src/ui/UserDetailsPage.qml',[
    ('title: user.displayPrimaryName','enabled: user !== null\n    title: user?.displayPrimaryName ?? ""'),
    ('function onApply() {','function onApply() {\n            if (!usersDetailPage.user) return'),
    ('function onReset() {','function onReset() {\n            if (!usersDetailPage.user) return'),
    ('function resolvePending() {','function resolvePending() {\n        if (!usersDetailPage.user) return'),
    ('usersDetailPage.user.displayPrimaryName)', '(usersDetailPage.user?.displayPrimaryName ?? ""))'),
    ('usersDetailPage.user.realName)', '(usersDetailPage.user?.realName ?? ""))'),
    ('source: usersDetailPage.user.faceValid ?', 'source: usersDetailPage.user?.faceValid ?'),
    ('name: user.realName','name: user?.realName ?? ""'),
    ('text: user.realName','text: user?.realName ?? ""'),
    ('text: user.name','text: user?.name ?? ""'),
    ('text: user.email','text: user?.email ?? ""'),
    ('!usersDetailPage.user.loggedIn','usersDetailPage.user !== null && !usersDetailPage.user.loggedIn'),
    ('toolTipText: usersDetailPage.user.isCurrentUser','toolTipText: usersDetailPage.user?.isCurrentUser'),
    ('|| !user.administrator', '|| (user !== null && !user.administrator)'),
    ('currentIndex: user.administrator ?', 'currentIndex: user?.administrator ?'),
    ('enabled: !usersDetailPage.user.isCurrentUser','enabled: usersDetailPage.user !== null && !usersDetailPage.user.isCurrentUser')
])

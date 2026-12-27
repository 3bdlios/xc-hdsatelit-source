"""XC boot options: the boot menu at every start, and starting from the boot drive first."""
import os
from subprocess import run

from Plugins.Plugin import PluginDescriptor
from Screens.ChoiceBox import ChoiceBox
from Screens.MessageBox import MessageBox
from Screens.Standby import TryQuitMainloop

BOOT = '/run/xc-boot'
FLAG = BOOT + '/xc/usb-system-menu'
CHOSEN = '/etc/xc-bootmenu-chosen'
ENVTOOL = '/usr/sbin/xc-boot-env'


def available():
    return os.path.isfile(BOOT + '/xc/raw-kernel-v1')


def menuShown():
    return os.path.isfile(FLAG)


def setMenuShown(show):
    if show:
        with open(FLAG, 'w') as flag:
            flag.write('XC boot menu\n')
    elif os.path.isfile(FLAG):
        os.remove(FLAG)
    # Updates keep this choice (xc-boot-default menu-default).
    open(CHOSEN, 'w').close()
    os.sync()


def driveFirst():
    result = run([ENVTOOL, 'status'], capture_output=True, text=True)
    return result.stdout.strip() if result.returncode == 0 else 'error'


class Options:
    def __init__(self, session):
        self.session = session
        self.show()

    def show(self):
        drive = driveFirst()
        menu = _('shown') if menuShown() else _('hidden')
        driveText = {'on': _('on'), 'off': _('off'), 'other': _('set in the recovery')}.get(drive, _('unknown'))
        self.drive = drive
        self.session.openWithCallback(self.chosen, ChoiceBox, title=_('XC boot options'), list=[
            (_('Boot menu at startup: %s') % menu, 'menu'),
            (_('Start from the boot drive first: %s') % driveText, 'drive')])

    def chosen(self, answer):
        if answer is None:
            return
        try:
            if answer[1] == 'menu':
                show = not menuShown()
                setMenuShown(show)
                text = _('The boot menu appears at every start.') if show else _('The receiver starts the default system directly.')
            else:
                if self.drive not in ('on', 'off'):
                    self.session.open(MessageBox, _('The boot settings of this receiver are managed by the recovery (Multiboot).'), MessageBox.TYPE_INFO)
                    return
                action = 'disable' if self.drive == 'on' else 'enable'
                result = run([ENVTOOL, action], capture_output=True, text=True)
                if result.returncode:
                    raise OSError(result.stderr.strip() or action)
                text = _('The receiver starts from the XC SD card or USB drive first, so a restart from Android returns to Enigma2.') if action == 'enable' else _('The receiver starts the factory system (Android) unless Enigma2 restarts it.')
        except OSError as error:
            self.session.open(MessageBox, _('The boot setting could not be saved: %s') % error, MessageBox.TYPE_ERROR)
            return
        self.session.open(MessageBox, text + '\n' + _('The setting applies at the next start.'), MessageBox.TYPE_INFO, timeout=6)


# Power & Restart > Restart in another image (HD Satelit: its own multiboot screen does not know the XC drive).
HDSATELIT = os.path.isfile('/etc/hdsatelit-model')


def readText(path):
    try:
        with open(path) as f:
            return f.read()
    except OSError:
        return ''


def slotTitles():
    """rootsubdir -> the name of the slot in the XC boot menu (bootconfig.txt)."""
    titles, title = {}, ''
    for line in readText(BOOT + '/bootconfig.txt').splitlines():
        line = line.strip()
        if line.startswith('[') and line.endswith(']'):
            title = line[1:-1]
        elif line.startswith('cmd=') and title:
            for word in line.split():
                if word.startswith('rootsubdir='):
                    titles[word[11:]] = title
    return titles


def slotsRoot():
    """Where the partition of the slots (root=UUID= of the running image) is mounted whole, or '' (then no slot is
    hidden: an HDD, another stick or an SD card start mounts it elsewhere than /media/hdd)."""
    uuid = ''
    for word in readText('/proc/cmdline').split():
        if word.startswith('root=UUID='):
            uuid = word[10:]
    device = os.path.realpath('/dev/disk/by-uuid/' + uuid) if uuid else ''
    for line in readText('/proc/mounts').splitlines():
        parts = line.split()
        if len(parts) > 1 and device and os.path.realpath(parts[0]) == device:
            point = parts[1].replace('\\040', ' ')
            if any(os.path.isdir('%s/linuxrootfs%d' % (point, n)) for n in range(1, 9)):
                return point
    return ''


def startEntries():
    titles = slotTitles()
    running = ''
    for word in readText('/proc/cmdline').split():
        if word.startswith('rootsubdir='):
            running = word[11:]
    root = slotsRoot()
    entries = []
    for n in range(1, 9):
        sub = ''
        for word in readText('%s/STARTUP_%d' % (BOOT, n)).split():
            if word.startswith('rootsubdir='):
                sub = word[11:]
        if not sub:
            continue
        # an empty slot is left out when the partition of the slots is found; else every slot is offered
        if root and sub != running and not os.path.isfile('%s/%s/sbin/init' % (root, sub)) and not os.path.isfile('%s/%s/usr/bin/enigma2' % (root, sub)):
            continue
        name = titles.get(sub, sub)
        text = _('Slot %d: %s') % (n, name) + (' (%s)' % _('running') if sub == running else '')
        entries.append((text, ('STARTUP_%d' % n, n)))
    if os.path.isfile(BOOT + '/STARTUP_ANDROID'):
        entries.append((_('Android'), ('STARTUP_ANDROID', 0)))
    return entries


def chooseStartup(name, slot):
    """The next start boots name; a slot becomes the default of the XC boot menu too (Android starts once)."""
    data = readText('%s/%s' % (BOOT, name))
    if not data.strip():
        raise OSError(name)
    tmp = BOOT + '/STARTUP.xc-new'
    with open(tmp, 'w') as f:
        f.write(data)
        f.flush()
        os.fsync(f.fileno())
    os.replace(tmp, BOOT + '/STARTUP')
    if slot:
        config = BOOT + '/bootconfig.txt'
        text = readText(config)
        if text:
            import re
            with open(config, 'w') as f:
                f.write(re.sub(r'(?m)^default=\d+', 'default=%d' % (slot - 1), text))
    os.sync()


class RestartImage:
    def __init__(self, session):
        self.session = session
        entries = startEntries()
        if not entries:
            session.open(MessageBox, _('No other image was found on the XC boot drive.'), MessageBox.TYPE_INFO)
            return
        session.openWithCallback(self.chosen, ChoiceBox, title=_('Restart in another image'), list=entries)

    def chosen(self, answer):
        if answer is None:
            return
        self.choice = answer[1]
        self.session.openWithCallback(self.confirmed, MessageBox, _('Restart the receiver in %s now?') % answer[0], MessageBox.TYPE_YESNO)

    def confirmed(self, yes):
        if not yes:
            return
        try:
            chooseStartup(*self.choice)
        except OSError as error:
            self.session.open(MessageBox, _('The boot setting could not be saved: %s') % error, MessageBox.TYPE_ERROR)
            return
        self.session.open(TryQuitMainloop, 2)


def restartImage(session, **kwargs):
    RestartImage(session)


def main(session, **kwargs):
    Options(session)


# Setup > System: the menu key is "extended" in OpenATV, "system" in OpenBH.
SYSTEM_MENU = 'system' if os.path.isfile('/usr/lib/enigma2/python/Tools/Multiboot.pyc') or os.path.isfile('/usr/lib/enigma2/python/Tools/Multiboot.py') else 'extended'


def menu(menuid, **kwargs):
    # HD Satelit: its system menu is "system_menu"
    if menuid in (SYSTEM_MENU, 'system_menu') and available():
        return [(_('XC boot options'), main, 'xc_bootmenu', 50)]
    if menuid == 'shutdown' and HDSATELIT and available():
        return [(_('Restart in another image'), restartImage, 'xc_restart_image', 50)]
    return []


def Plugins(**kwargs):
    return [PluginDescriptor(name=_('XC boot options'), description=_('Boot menu and boot drive settings'), where=PluginDescriptor.WHERE_MENU, fnc=menu)]

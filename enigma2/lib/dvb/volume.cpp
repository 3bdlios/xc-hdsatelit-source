/* Modified for the XCONN X-CYBER (XC drivers, Amlogic S905X3), December 2026 */
#include <lib/base/eerror.h>
#include <lib/dvb/volume.h>
#include <stdio.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <unistd.h>
#ifdef GTX_DVB_AV
#include <math.h>
#include <string.h>
#include <sound/asound.h>
#endif

#if HAVE_DVB_API_VERSION < 3
#define VIDEO_DEV "/dev/dvb/card0/video0"
#define AUDIO_DEV "/dev/dvb/card0/audio0"
#include <ost/audio.h>
#include <ost/video.h>
#else
#define VIDEO_DEV "/dev/dvb/adapter0/video0"
#define AUDIO_DEV "/dev/dvb/adapter0/audio0"
#include <linux/dvb/audio.h>
#include <linux/dvb/video.h>
#endif

eDVBVolumecontrol* eDVBVolumecontrol::instance = NULL;

#ifdef GTX_DVB_AV
/* XC: the sound of the box is played by dreamaudiod, which applies the ALSA "Master" control (0..255, -51 dB + 0.2 dB a
   step); AUDIO_SET_MIXER does not reach it. Written by name through the control device, without libasound. */
static void xcAlsaWrite(const char *name, long value)
{
	int fd = ::open("/dev/snd/controlC0", O_RDWR | O_CLOEXEC);
	if (fd < 0)
		return;
	struct snd_ctl_elem_value v;
	memset(&v, 0, sizeof(v));
	v.id.iface = SNDRV_CTL_ELEM_IFACE_MIXER;
	strncpy((char *)v.id.name, name, sizeof(v.id.name) - 1);
	v.value.integer.value[0] = value;
	v.value.integer.value[1] = value;
	if (::ioctl(fd, SNDRV_CTL_IOCTL_ELEM_WRITE, &v) < 0)
		eDebug("[eDVBVolumecontrol] ALSA %s: %m", name);
	::close(fd);
}

/* the level (0..100) on a log scale as the other XC images: 100 = 0 dB */
static void xcAlsaLevel(int level)
{
	long db100 = -5100;
	if (level >= 100)
		db100 = 0;
	else if (level > 0)
		db100 = (long)(2000.0 * log10(level / 100.0));
	if (db100 < -5100)
		db100 = -5100;
	xcAlsaWrite("Master", (db100 + 5100) / 20);
}

/* Master stops at -51 dB, not at silence: the outputs of the chip are muted as well */
static void xcAlsaMute(bool on)
{
	xcAlsaWrite("Audio hdmi-out mute", on ? 1 : 0);
	xcAlsaWrite("Audio spdif mute", on ? 1 : 0);
	xcAlsaWrite("Audio spdif_b mute", on ? 1 : 0);
}
#endif

eDVBVolumecontrol* eDVBVolumecontrol::getInstance()
{
	if (instance == NULL)
		instance = new eDVBVolumecontrol;
	return instance;
}

eDVBVolumecontrol::eDVBVolumecontrol() : muted(false), pistaPlaciiTacuta(false)
{
	volumeUnMute();
	setVolume(100, 100);
}

int eDVBVolumecontrol::openMixer()
{
	return open( AUDIO_DEV, O_RDWR );
}

void eDVBVolumecontrol::closeMixer(int fd)
{
	close(fd);
}

void eDVBVolumecontrol::volumeUp(int left, int right)
{
	setVolume(leftVol + left, rightVol + right);
}

void eDVBVolumecontrol::volumeDown(int left, int right)
{
	setVolume(leftVol - left, rightVol - right);
}

int eDVBVolumecontrol::checkVolume(int vol)
{
	if (vol < 0)
		vol = 0;
	else if (vol > 100)
		vol = 100;
	return vol;
}

void eDVBVolumecontrol::setVolume(int left, int right)
{
		/* left, right is 0..100 */
	leftVol = checkVolume(left);
	rightVol = checkVolume(right);
	
		/* convert to -1dB steps */
	left = 63 - leftVol * 63 / 100;
	right = 63 - rightVol * 63 / 100;
		/* now range is 63..0, where 0 is loudest */

#if HAVE_DVB_API_VERSION < 3
	audioMixer_t mixer;
#else
	audio_mixer_t mixer;
#endif

#if HAVE_DVB_API_VERSION < 3
		/* convert to linear scale. 0 = loudest, ..63 */
	mixer.volume_left = 63.0-pow(1.068241, 63-left);
	mixer.volume_right = 63.0-pow(1.068241, 63-right);
#else
	mixer.volume_left = left;
	mixer.volume_right = right;
#endif

	eDebug("Setvolume: %d %d (raw)", leftVol, rightVol);
#ifdef GTX_DVB_AV
	xcAlsaLevel(muted ? 0 : leftVol);
#endif
	eDebug("Setvolume: %d %d (-1db)", left, right);
#if HAVE_DVB_API_VERSION < 3
	eDebug("Setvolume: %d %d (lin)", mixer.volume_left, mixer.volume_right);
#endif

	int fd = openMixer();
	if (fd >= 0)
	{
#ifdef HAVE_DVB_API_VERSION
		ioctl(fd, AUDIO_SET_MIXER, &mixer);
#endif
		closeMixer(fd);
		return;
	}

	//HACK?
	FILE *f;
	if((f = fopen("/proc/stb/avs/0/volume", "wb")) == NULL) {
		eDebug("cannot open /proc/stb/avs/0/volume(%m)");
		return;
	}

	fprintf(f, "%d", left); /* in -1dB */

	fclose(f);
}

int eDVBVolumecontrol::getVolume()
{
	return leftVol;
}

bool eDVBVolumecontrol::isMuted()
{
	return muted;
}


void eDVBVolumecontrol::volumeMute()
{
	int fd = openMixer();
#ifdef HAVE_DVB_API_VERSION	
	ioctl(fd, AUDIO_SET_MUTE, true);
#endif
	closeMixer(fd);
	muted = true;
#ifdef GTX_DVB_AV
	xcAlsaLevel(0);
	xcAlsaMute(true);
#endif

	//HACK?
	FILE *f;
	if((f = fopen("/proc/stb/audio/j1_mute", "wb")) == NULL) {
		eDebug("cannot open /proc/stb/audio/j1_mute(%m)");
		return;
	}
	
	fprintf(f, "%d", 1);

	fclose(f);
}

void eDVBVolumecontrol::volumeUnMute()
{
	int fd = openMixer();
#ifdef HAVE_DVB_API_VERSION
	ioctl(fd, AUDIO_SET_MUTE, pistaPlaciiTacuta ? 1 : 0);   /* pista placii tacuta de egalizator ramane tacuta */
#endif
	closeMixer(fd);
	muted = false;
#ifdef GTX_DVB_AV
	xcAlsaMute(false);
	xcAlsaLevel(leftVol);
#endif

	//HACK?
	FILE *f;
	if((f = fopen("/proc/stb/audio/j1_mute", "wb")) == NULL) {
		eDebug("cannot open /proc/stb/audio/j1_mute(%m)");
		return;
	}
	
	fprintf(f, "%d", 0);

	fclose(f);
}

/* Egalizatorul la canalele TV pe HiSilicon (lib/service/servicedvb.cpp, selectAudioStream): imaginea si sunetul au acelasi
   player, iar AUDIO_STOP / AUDIO_PLAY pe decodorul de sunet in mijlocul imaginii o opresc 0,3-1,2 s (masurat pe SF8008,
   16.11.2026, unelte/stb/masoara_inghetare_egalizator.py). AUDIO_SET_MUTE taie acolo numai pista decodorului placii
   (/proc/msp/sound0: Track(0) master), nu iesirile, si nu opreste imaginea; sunetul egalizatorului e alta pista (ALSA).
   /proc/stb/audio/j1_mute taie iesirile, deci nu se atinge aici. Tacerea pistei ramane peste zap-uri si peste schimbarea
   pistei de sunet (masurat), deci se trimite numai la schimbare. */
void eDVBVolumecontrol::setPistaPlaciiTacuta(bool tacuta)
{
	if (tacuta == pistaPlaciiTacuta)
		return;
	pistaPlaciiTacuta = tacuta;
	eDebug("[eDVBVolumecontrol] pista placii %s (egalizatorul)", tacuta ? "tacuta" : "redata");
	int fd = openMixer();
	if (fd < 0)
		return;
#ifdef HAVE_DVB_API_VERSION
	ioctl(fd, AUDIO_SET_MUTE, (muted || tacuta) ? 1 : 0);
#endif
	closeMixer(fd);
}

void eDVBVolumecontrol::volumeToggleMute()
{
	if (isMuted())
		volumeUnMute();
	else
		volumeMute();
}

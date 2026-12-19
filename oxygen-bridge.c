/*
 * oxygen-bridge: re-expose an M-Audio Oxygen Pro "Editor" ALSA sequencer port
 * under the Windows MIDI device names the M-Audio Preset Editor looks for,
 * so the editor can find the keyboard when it runs under Wine.
 *
 * The editor only opens devices named exactly "MIDIIN4 (<model>)" and
 * "MIDIOUT4 (<model>)". Wine names ALSA ports after the Linux port name
 * (e.g. "Oxygen Pro 61 Editor"), so the editor never sees the keyboard.
 * This program creates two ports with the Windows names and passes events
 * through unchanged in both directions.
 *
 * Usage: oxygen-bridge [MODEL] [ALSA_PORT]
 *   MODEL      default "Oxygen Pro 61"
 *   ALSA_PORT  default "<MODEL>:3" (the 4th port, "... Editor")
 *
 * SPDX-License-Identifier: MIT
 */
#include <alsa/asoundlib.h>
#include <stdio.h>

int main(int argc, char **argv)
{
    const char *model = argc > 1 ? argv[1] : "Oxygen Pro 61";
    char target[128], in_name[64], out_name[64], client_name[64];
    snd_seq_t *seq;
    snd_seq_addr_t ed;

    if (argc > 2)
        snprintf(target, sizeof target, "%s", argv[2]);
    else
        snprintf(target, sizeof target, "%s:3", model);
    snprintf(in_name, sizeof in_name, "MIDIIN4 (%s)", model);
    snprintf(out_name, sizeof out_name, "MIDIOUT4 (%s)", model);
    snprintf(client_name, sizeof client_name, "%s (Windows names)", model);

    if (snd_seq_open(&seq, "default", SND_SEQ_OPEN_DUPLEX, 0) < 0) {
        fprintf(stderr, "cannot open ALSA sequencer\n");
        return 1;
    }
    /* Resolve the keyboard before naming ourselves, or a prefix match could find this client. */
    if (snd_seq_parse_address(seq, &ed, target) < 0) {
        fprintf(stderr, "ALSA port '%s' not found (is the keyboard plugged in?)\n", target);
        return 1;
    }
    snd_seq_set_client_name(seq, client_name);

    /* Input side: the editor reads from this. WRITE lets us subscribe it to the keyboard. */
    int in = snd_seq_create_simple_port(seq, in_name,
        SND_SEQ_PORT_CAP_READ | SND_SEQ_PORT_CAP_SUBS_READ | SND_SEQ_PORT_CAP_WRITE,
        SND_SEQ_PORT_TYPE_MIDI_GENERIC | SND_SEQ_PORT_TYPE_APPLICATION);
    /* Output side: the editor writes to this; events go to the keyboard. */
    int out = snd_seq_create_simple_port(seq, out_name,
        SND_SEQ_PORT_CAP_WRITE | SND_SEQ_PORT_CAP_SUBS_WRITE,
        SND_SEQ_PORT_TYPE_MIDI_GENERIC | SND_SEQ_PORT_TYPE_APPLICATION);
    if (in < 0 || out < 0 || snd_seq_connect_from(seq, in, ed.client, ed.port) < 0) {
        fprintf(stderr, "failed to set up ports\n");
        return 1;
    }
    fprintf(stderr, "bridging %d:%d <-> '%s' / '%s'\n", ed.client, ed.port, in_name, out_name);

    for (;;) {
        snd_seq_event_t *ev;
        if (snd_seq_event_input(seq, &ev) < 0)
            continue;
        if (ev->type == SND_SEQ_EVENT_PORT_UNSUBSCRIBED || ev->type == SND_SEQ_EVENT_CLIENT_EXIT)
            continue;
        if (ev->dest.port == in && ev->source.client == ed.client && ev->source.port == ed.port) {
            snd_seq_ev_set_source(ev, in);
            snd_seq_ev_set_subs(ev);
        } else if (ev->dest.port == out) {
            snd_seq_ev_set_source(ev, out);
            snd_seq_ev_set_dest(ev, ed.client, ed.port);
        } else {
            continue;
        }
        snd_seq_ev_set_direct(ev);
        snd_seq_event_output_direct(seq, ev);
    }
}

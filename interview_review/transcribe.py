import json
import os
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / '.interview-tools'))
from faster_whisper import WhisperModel

def stamp(t):
    return f'{int(t)//60:02d}:{int(t)%60:02d}'

if __name__ == '__main__':
    started = time.monotonic()
    print('Loading local speech recognition model...', flush=True)
    model = WhisperModel('small', device='cpu', compute_type='int8',
                         cpu_threads=8, download_root=str(ROOT / '.interview-tools' / 'models'))
    segments, info = model.transcribe(str(ROOT / 'mianshi.m4a'), language='zh',
        beam_size=5, vad_filter=True, condition_on_previous_text=False,
        initial_prompt='嵌入式软件面试。技术词汇：Sensor、ISP、VPSS、VENC、H.264、AAC、RTSP、RTP、RTCP、TCP、UDP、IDR、SPS、PPS、NALU、select、epoll、Linux、C++、线程池、缓冲区。')
    print(f'Audio duration: {info.duration:.1f}s', flush=True)
    out = ROOT / 'interview_review'
    with (out / 'transcript.jsonl').open('w', encoding='utf-8') as jf, (out / 'transcript.txt').open('w', encoding='utf-8') as tf:
        for segment in segments:
            record = {'start': segment.start, 'end': segment.end, 'text': segment.text,
                      'avg_logprob': segment.avg_logprob, 'no_speech_prob': segment.no_speech_prob}
            jf.write(json.dumps(record, ensure_ascii=False) + '\n')
            jf.flush()
            line = f'[{stamp(segment.start)}–{stamp(segment.end)}] {segment.text}'
            tf.write(line + '\n')
            tf.flush()
            print(line, flush=True)
    print(f'Complete. Elapsed: {time.monotonic() - started:.0f}s', flush=True)

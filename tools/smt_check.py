#!/usr/bin/env python3
"""Selected mathematical lemmas, not C++ source verification.
Optional local Z3 shared library; no dependency for the ASC runtime.
"""
import ctypes as C, ctypes.util, pathlib, os, sys
lib=os.environ.get('Z3_LIBRARY') or ctypes.util.find_library('z3')
if not lib:sys.exit('UNAVAILABLE: Z3 library')
z=C.CDLL(lib);z.Z3_get_full_version.restype=C.c_char_p
z.Z3_mk_config.restype=C.c_void_p;z.Z3_mk_context.argtypes=[C.c_void_p];z.Z3_mk_context.restype=C.c_void_p
z.Z3_eval_smtlib2_string.argtypes=[C.c_void_p,C.c_char_p];z.Z3_eval_smtlib2_string.restype=C.c_char_p
z.Z3_del_context.argtypes=[C.c_void_p];z.Z3_del_config.argtypes=[C.c_void_p]
def solve(body, timeout=3000):
 cfg=z.Z3_mk_config();ctx=z.Z3_mk_context(cfg);z.Z3_del_config(cfg)
 try:return z.Z3_eval_smtlib2_string(ctx,(f'(set-option :timeout {timeout})\n'+body+'\n(check-sat)\n').encode()).decode().strip()
 finally:z.Z3_del_context(ctx)
if __name__=='__main__':
 root=pathlib.Path(__file__).resolve().parents[1];p=root/'docs/lemmas';p.mkdir(exist_ok=True)
 lemmas={
 'carry_inverse':'''(set-logic QF_BV)
(declare-const y (_ BitVec 1))
(declare-const x (_ BitVec 1))
(declare-const c (_ BitVec 1))
(define-fun a () (_ BitVec 1) (bvxor (bvxor y x) c))
(define-fun s () (_ BitVec 2) (bvadd (bvadd ((_ zero_extend 1) a) ((_ zero_extend 1) x)) ((_ zero_extend 1) c)))
(assert (not (= ((_ extract 0 0) s) y)))''',
 'carry_split':'''(set-logic QF_BV)
(declare-const a (_ BitVec 1))
(declare-const y (_ BitVec 1))
(declare-const c (_ BitVec 1))
(define-fun b () (_ BitVec 1) (bvxor (bvxor y a) c))
(define-fun s () (_ BitVec 2) (bvadd (bvadd ((_ zero_extend 1) a) ((_ zero_extend 1) b)) ((_ zero_extend 1) c)))
(assert (not (= ((_ extract 0 0) s) y)))''',
 'unsigned_add_guard':'''(set-logic QF_BV)
(declare-const a (_ BitVec 64))
(declare-const b (_ BitVec 64))
(define-fun s () (_ BitVec 65) (bvadd ((_ zero_extend 1) a) ((_ zero_extend 1) b)))
(assert (not (= (bvule a (bvsub #xffffffffffffffff b)) (= ((_ extract 64 64) s) #b0))))''',
 'portable_modular_add':'''(set-logic QF_LIA)
(declare-const x Int)(declare-const y Int)(declare-const m Int)
(assert (and (> m 0) (<= m 18446744073709551615) (<= 0 x) (< x m) (<= 0 y) (< y m)))
(define-fun r () Int (ite (>= x (- m y)) (- x (- m y)) (+ x y)))
(assert (or (< r 0) (>= r m) (not (= r (ite (>= (+ x y) m) (- (+ x y) m) (+ x y))))))''',
 'shannon_exchange':'''(set-logic QF_BV)
(declare-const a Bool)(declare-const b Bool)
(declare-const f00 Bool)(declare-const f01 Bool)(declare-const f10 Bool)(declare-const f11 Bool)
(assert (not (= (ite a (ite b f11 f10) (ite b f01 f00)) (ite b (ite a f11 f01) (ite a f10 f00)))))''',
 'clipped_interval_translation':'''(set-logic QF_BV)
(declare-const lo (_ BitVec 64))(declare-const hi (_ BitVec 64))(declare-const x (_ BitVec 64))(declare-const bound (_ BitVec 64))
(assert (and (bvule lo hi) (bvule hi bound) (bvule x bound) (bvule lo (bvsub bound x))))
(define-fun h () (_ BitVec 64) (ite (bvule hi (bvsub bound x)) hi (bvsub bound x)))
(assert (or (bvugt (bvadd lo x) (bvadd h x)) (bvugt (bvadd h x) bound)))'''
 }
 print('Z3',z.Z3_get_full_version().decode());ok=True
 for name,body in lemmas.items():
  (p/(name+'.smt2')).write_text(body+'\n(check-sat)\n');res=solve(body);print(name,res);ok&=res=='unsat'
 sys.exit(0 if ok else 1)

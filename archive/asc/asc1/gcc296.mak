###########################################################
###########################################################
.SUFFIXES: .h .c .o


###########################################################
###########################################################

CC = /usr/bin/gcc
ASC1_OBJS = p1_addre.o \
p1_all.o \
p1_alloc.o \
p1_andbo.o \
p1_andco.o \
p1_andfo.o \
p1_andif.o \
p1_any.o \
p1_assem.o \
p1_assig.o \
p1_assoc.o \
p1_auxil.o \
p1_body.o \
p1_call.o \
p1_conve.o \
p1_decla.o \
p1_decl_.o \
p1_defin.o \
p1_deflo.o \
p1_defva.o \
p1_dimp.o \
p1_dummy.o \
p1_dump.o \
p1_eleme.o \
p1_error.o \
p1_expre.o \
p1_for.o \
p1_get.o \
p1_ident.o \
p1_if.o \
p1_inclu.o \
p1_init.o \
p1_keywo.o \
p1_load.o \
p1_logex.o \
p1_loop.o \
p1_main.o \
p1_msg.o \
p1_msgin.o \
p1_next.o \
p1_np.o \
p1_param.o \
p1_parse.o \
p1_p_cod.o \
p1_read.o \
p1_recur.o \
p1_relea.o \
p1_retur.o \
p1_scann.o \
p1_setsc.o \
p1_s_for.o \
p1_shape.o \
p1_state.o \
p1_stop.o \
p1_subsc.o \
p1_sumdi.o \
p1_s_whi.o \
p1_symta.o \
p1_while.o 


###########################################################
###########################################################
all: asc1

###########################################################
###########################################################
asc1: $(ASC1_OBJS)
	$(CC) $(ASC1_OBJS) -o asc1

.c.o:
	gcc -c $<  

clean:
	rm -f core *.o *~ asc1

unix:
	mv *.o asc1 debug

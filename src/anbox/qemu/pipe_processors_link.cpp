/*
 * Keeps the qemu pipe processors in libanbox.so when the anbox sources are
 * linked from the static anbox-core archive.
 *
 * PublishedSocketConnector hands a client to PipeConnectionCreator, which
 * builds its processor inside pipe_connection_creator.cpp and only ever calls
 * it through the virtual network::MessageProcessor interface. Nothing else
 * names CameraMessageProcessor, so with -ffunction-sections the linker drops
 * it and the guest's camera connection is answered by NullMessageProcessor
 * even though the camera sources were compiled in.
 *
 * libanbox.cpp refers to guest_pipe_processor_keepalive, so the archive index
 * is asked for this object. The reference to PipeConnectionCreator's
 * constructor makes the linker take the object that holds it, and that object
 * also holds identify_client() and create_processor(), so the processors and
 * the camera service come along. The reference has to be strong: a weak one
 * counts as satisfied up front and the archive member is never extracted. The
 * definition is weak, so a build that links the sources directly rather than
 * from an archive may provide its own without clashing.
 */

#include <memory>

#include "anbox/qemu/pipe_connection_creator.h"

class Renderer;

/* PipeConnectionCreator's constructor. The name is the mangling of
 *   PipeConnectionCreator(std::shared_ptr<Renderer>,
 *                        std::shared_ptr<Runtime>,
 *                        std::shared_ptr<application::SensorsState>,
 *                        std::shared_ptr<application::GpsInfoBroker>)
 * built against the NDK's libc++, whose std::shared_ptr is
 * std::__ndk1::shared_ptr. A host build with another standard library mangles
 * the name differently; the alias then resolves against whatever libc++ the
 * link uses, so keep this in step with the constructor in
 * pipe_connection_creator.h. */
using PipeCreatorCtor =
    std::shared_ptr<anbox::qemu::PipeConnectionCreator> (*)(
        std::shared_ptr<Renderer>, std::shared_ptr<anbox::Runtime>,
        std::shared_ptr<anbox::application::SensorsState>,
        std::shared_ptr<anbox::application::GpsInfoBroker>);

extern PipeCreatorCtor anbox_pipe_creator_ctor __asm__(
    "_ZN5anbox4qemu21PipeConnectionCreatorC1ENSt6__ndk110shared_ptrI8RendererEE"
    "NS3_INS_7RuntimeEEENS3_INS_11application12SensorsStateEEENS3_"
    "INS8_13GpsInfoBrokerEEE");

extern "C" void guest_pipe_processor_keepalive(void) __attribute__((weak));
extern "C" void guest_pipe_processor_keepalive(void) {
  /* Never called; the reference above is what links the processors in. */
  if (anbox_pipe_creator_ctor == nullptr)
    return;
}

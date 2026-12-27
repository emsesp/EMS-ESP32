mcu-uuid-log |Build Status|
===========================

Description
-----------

Microcontroller logging framework

Purpose
-------

Provides a framework for handling log messages. It is safe
to log from any task, but not from an interrupt. Handlers are called from
the task that logs and must lock their own queue.

Documentation
-------------

`Read the documentation <https://mcu-uuid-log.readthedocs.io/>`_ generated
from the docs_ directory.

.. _docs: docs/

.. |Build Status| image:: https://travis-ci.org/nomis/mcu-uuid-log.svg?branch=master
   :target: https://travis-ci.org/nomis/mcu-uuid-log

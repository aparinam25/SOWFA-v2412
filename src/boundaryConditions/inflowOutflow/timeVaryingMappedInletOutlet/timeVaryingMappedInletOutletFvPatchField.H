/*---------------------------------------------------------------------------*\
  =========                 |
  \\      /  F ield         | OpenFOAM: The Open Source CFD Toolbox
   \\    /   O peration     | Website:  https://openfoam.org
    \\  /    A nd           | Copyright (C) 2011-2018 OpenFOAM Foundation
     \\/     M anipulation  |
-------------------------------------------------------------------------------
    Modified for OpenFOAM v2412 (ESI) by the SOWFA-v2412 port, 2026
-------------------------------------------------------------------------------
License
    This file is part of OpenFOAM.

    OpenFOAM is free software: you can redistribute it and/or modify it
    under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    OpenFOAM is distributed in the hope that it will be useful, but WITHOUT
    ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
    FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
    for more details.

    You should have received a copy of the GNU General Public License
    along with OpenFOAM.  If not, see <http://www.gnu.org/licenses/>.


Class
    Foam::timeVaryingMappedInletOutletFvPatchField

Description
    Mixed inflow/outflow boundary condition for atmospheric LES (SOWFA).

    Inflow faces (phi < 0): value is taken from time- and space-interpolated
    boundary data, exactly as timeVaryingMappedFixedValue does.
    Outflow faces (phi >= 0): zero gradient.

    OpenFOAM v2412 port: the space/time mapping is delegated to ESI's
    PatchFunction1Types::MappedFile, so all of its options are supported
    (setAverage, offset, perturb, mapMethod, fieldTable, dataDir, points,
    sample, sampleFormat, readOptions, ...).  Data files are read with
    rawIOField: a FoamFile header (ascii or binary) is honoured; headerless
    files are read as ascii.

Usage
    \table
        Property     | Description                        | Required | Default
        phi          | Flux field name                    | no  | phi
        fixesValue   | Treat patch as fixed for adjustPhi /
                       pressure reference                 | no  | false
        setAverage   | Keep the mapped average           | no  | false
        offset       | PatchFunction1 offset             | no  | Zero
        mapMethod    | planar / nearest                  | no  | planar
        dataDir      | Top-level data directory          | no  | constant/boundaryData/<patch>
        points       | Points file relative to dataDir   | no  | points
        sample       | Sub-directory in time directories | no  | ""
        fieldTable   | Name of field file                | no  | field name
    \endtable

    \verbatim
    <patch name>
    {
        type            timeVaryingMappedInletOutlet;
        value           uniform (10 0 0);   // optional
    }
    \endverbatim

    The legacy SOWFA-6 key "format" is accepted and ignored (the format is
    detected from the file header).

SourceFiles
    timeVaryingMappedInletOutletFvPatchField.C

\*---------------------------------------------------------------------------*/

#ifndef timeVaryingMappedInletOutletFvPatchField_H
#define timeVaryingMappedInletOutletFvPatchField_H

#include "mixedFvPatchFields.H"
#include "surfaceFields.H"
#include "MappedFile.H"

// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //

namespace Foam
{

/*---------------------------------------------------------------------------*\
          Class timeVaryingMappedInletOutletFvPatchField Declaration
\*---------------------------------------------------------------------------*/

template<class Type>
class timeVaryingMappedInletOutletFvPatchField
:
    public mixedFvPatchField<Type>
{
    // Private Data

        //- Name of flux field
        word phiName_;

        //- Does this boundary fix values (for adjustPhi / pressure reference)
        bool fixesValue_;

        //- Time/space mapped inflow data
        autoPtr<PatchFunction1Types::MappedFile<Type>> mappedValue_;


    // Private Member Functions

        //- Clone the mapped-file function onto this patch
        autoPtr<PatchFunction1Types::MappedFile<Type>> cloneMapped
        (
            const timeVaryingMappedInletOutletFvPatchField<Type>& ptf
        ) const;


public:

    //- Runtime type information
    TypeName("timeVaryingMappedInletOutlet");


    // Constructors

        //- Construct from patch and internal field
        timeVaryingMappedInletOutletFvPatchField
        (
            const fvPatch&,
            const DimensionedField<Type, volMesh>&
        );

        //- Construct from patch, internal field and dictionary
        timeVaryingMappedInletOutletFvPatchField
        (
            const fvPatch&,
            const DimensionedField<Type, volMesh>&,
            const dictionary&
        );

        //- Construct by mapping onto a new patch
        timeVaryingMappedInletOutletFvPatchField
        (
            const timeVaryingMappedInletOutletFvPatchField<Type>&,
            const fvPatch&,
            const DimensionedField<Type, volMesh>&,
            const fvPatchFieldMapper&
        );

        //- Copy construct
        timeVaryingMappedInletOutletFvPatchField
        (
            const timeVaryingMappedInletOutletFvPatchField<Type>&
        );

        //- Copy construct setting internal field reference
        timeVaryingMappedInletOutletFvPatchField
        (
            const timeVaryingMappedInletOutletFvPatchField<Type>&,
            const DimensionedField<Type, volMesh>&
        );

        //- Return a clone
        virtual tmp<fvPatchField<Type>> clone() const
        {
            return fvPatchField<Type>::Clone(*this);
        }

        //- Clone with an internal field reference
        virtual tmp<fvPatchField<Type>> clone
        (
            const DimensionedField<Type, volMesh>& iF
        ) const
        {
            return fvPatchField<Type>::Clone(*this, iF);
        }


    // Member Functions

        //- True if this patch fixes a value (adjustPhi, pressure reference)
        virtual bool fixesValue() const
        {
            return fixesValue_;
        }

        //- Set fixesValue (used by superDeliciousVanilla)
        void setFixesValue(bool b)
        {
            fixesValue_ = b;
        }

        //- Inflow/outflow switch from the sign of phi
        void updateInletOutlet();

        //- Update refValue from the mapped boundary data
        void updateFixedValue();


        // Mapping

            virtual void autoMap(const fvPatchFieldMapper&);

            virtual void rmap(const fvPatchField<Type>&, const labelList&);


        // Evaluation

            virtual void updateCoeffs();


        //- Write
        virtual void write(Ostream&) const;


    // Member Operators

        //- Needed so that bound() updates boundary values (see SOWFA-6 notes)
        virtual void operator=(const fvPatchField<Type>& pvf);

        // Keep the remaining mixed operators visible
        using mixedFvPatchField<Type>::operator=;
};


// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //

} // End namespace Foam

// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //

#ifdef NoRepository
    #include "timeVaryingMappedInletOutletFvPatchField.C"
#endif

// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //

#endif

// ************************************************************************* //
